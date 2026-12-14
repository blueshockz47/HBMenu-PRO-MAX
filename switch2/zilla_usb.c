// SPDX-License-Identifier: GPL-3.0-or-later
#include "zilla_usb.h"
#include "zilla_usb_lease.h"
#include "third_party/usbdirect/mtp.h"
#include "third_party/usbdirect/transport.h"
#include "third_party/usbdirect/status.h"
#include <switch.h>
#include <stdio.h>
#include <string.h>

static volatile int stop;
static bool started,awake,attempted;
static Thread worker;
static MtpEjectGate eject_gate;
static atomic_bool eject_complete;
static ZillaSdLease sd;
static bool stopping(void){return __atomic_load_n(&stop,__ATOMIC_ACQUIRE)!=0;}

// UI thread only. Blank the display, not the console or the USB worker.
static bool display_sleeping,backlight_off;
void zillaUsbSleepDisplay(void){
    if(display_sleeping||!zillaUsbCanSleepDisplay(zillaUsbView().state))return;
    display_sleeping=true;
    // Black frames also cover docked displays or hosts without this service.
    backlight_off=R_SUCCEEDED(appletSetLcdBacklightOffEnabled(true));
}
void zillaUsbWakeDisplay(void){
    if(backlight_off)appletSetLcdBacklightOffEnabled(false);
    display_sleeping=backlight_off=false;
}
bool zillaUsbDisplaySleeping(void){return display_sleeping;}

bool zillaUsbTryLocal(void){return zilla_sd_acquire(&sd,ZILLA_SD_LOCAL);}
bool zillaUsbLocalOwnsStorage(void){return atomic_load_explicit(&sd.owner,memory_order_acquire)==ZILLA_SD_LOCAL;}
void zillaUsbEndLocal(void){zilla_sd_release(&sd,ZILLA_SD_LOCAL);}
unsigned zillaUsbRevision(void){return atomic_load_explicit(&sd.revision,memory_order_acquire);}

static bool claim_usb(void){
    // Give the browser time to release a transient per-frame lock. Do not
    // interrupt FTP or any outstanding local copy, ZIP, editor or dialog job.
    for (unsigned attempt=0;attempt<25&&!stopping();attempt++){
        if(zilla_sd_acquire(&sd,ZILLA_SD_USB)){
            awake=R_SUCCEEDED(appletSetMediaPlaybackState(true));
            return true;
        }
        svcSleepThread(20000000);
    }
    return false;
}

static void release_usb(void){
    if(awake){appletSetMediaPlaybackState(false);awake=false;}
    zilla_sd_release(&sd,ZILLA_SD_USB);
}

static void run(void *unused){
    (void)unused;
    static const char serial[]="NS2XHBMENUUSB001";
    const mtp_config_t config={
        .root_path="sdmc:/",.storage_desc="SD Card",.manufacturer="Nintendo",
        .model="NS2x hbmenu",.friendly_name="NS2x hbmenu USBDirect",.version="NS2xZilla USBDirect 0.6.1-RC1",
        .serial=serial,.stop=&stop,.acquire_storage=claim_usb,.release_storage=release_usb,
        .eject_gate=&eject_gate
    };
    tp_set_serial(serial);
    tp_set_stop_flag(&stop);
    if(!mtp_init(&config))status_set_error("USB transfer buffers unavailable");
    else if(!stopping()){
        if(tp_init()==TP_OK){
            mtp_run();
            tp_exit();
            /* Let Windows observe removal before another enable. */
            if(atomic_load_explicit(&eject_gate.state,memory_order_acquire)==MTP_EJECT)
                svcSleepThread(500000000ull);
        }else{
            status_set_error("USB setup failed: %s (%08x)",tp_last_step(),tp_last_result());
            fprintf(stderr,"NS2xZilla USB: %s (%08x)\n",tp_last_step(),tp_last_result());
        }
    }
    mtp_exit();
    atomic_store_explicit(&eject_complete,true,memory_order_release);
}
/* Called only on the browser/UI thread. Reap only a completed worker;
 * never wait for an in-flight MTP operation on the UI thread. */
bool zillaUsbStart(void){
    if(started){
        if(!atomic_load_explicit(&eject_complete,memory_order_acquire))return false;
        threadWaitForExit(&worker);
        threadClose(&worker);
        started=false;
    }
    attempted=true;
    __atomic_store_n(&stop,0,__ATOMIC_RELEASE);
    atomic_store_explicit(&eject_gate.state,MTP_IDLE,memory_order_release);
    atomic_store_explicit(&eject_complete,false,memory_order_release);
    status_init();
    Result rc=threadCreate(&worker,run,NULL,NULL,0x20000,0x2B,-2);
    if(R_SUCCEEDED(rc)){
        rc=threadStart(&worker);
        if(R_SUCCEEDED(rc)){started=true;return true;}
        threadClose(&worker);
    }
    status_set_error("USB worker unavailable (%08x)",rc);
    return false;
}
bool zillaUsbRequestCancel(void){
    if (!started || stopping() || !mtp_request_cancel()) return false;
    status_log("Cancel requested on Switch");
    return true;
}
bool zillaUsbRequestEject(void){
    if(!started||!mtp_gate_eject(&eject_gate))return false;
    __atomic_store_n(&stop,1,__ATOMIC_RELEASE);
    return true;
}
void zillaUsbStop(void){
    zillaUsbWakeDisplay();
    __atomic_store_n(&stop,1,__ATOMIC_RELEASE);
    if(started){
        threadWaitForExit(&worker);
        threadClose(&worker);
        started=false;
    }
    attempted=false;
}
ZillaUsbView zillaUsbView(void){
    ZillaUsbView v={.eta_seconds=UINT64_MAX};
    if(!attempted){v.state=ZUS_OFF;return v;}
    if(atomic_load_explicit(&eject_gate.state,memory_order_acquire)==MTP_EJECT){
        v.state=atomic_load_explicit(&eject_complete,memory_order_acquire)?ZUS_EJECTED:ZUS_EJECTING;
        return v;
    }
    app_status_t s;
    status_snapshot(&s);
    switch(s.state){
        case ST_WAITING_CABLE:v.state=ZUS_WAITING;break;
        case ST_CONNECTED:v.state=ZUS_LINK;break;
        case ST_SESSION:v.state=ZUS_READY;break;
        case ST_TRANSFER:v.state=ZUS_TRANSFER;break;
        case ST_FINALIZING:v.state=ZUS_FINALIZING;break;
        case ST_COMPLETE:v.state=ZUS_COMPLETE;break;
        case ST_ERROR:v.state=ZUS_ERROR;break;
        default:v.state=ZUS_STARTING;break;
    }
    v.max_packet=s.usb_speed_mps;
    v.cancelling=mtp_cancel_pending();
    const uint64_t now=status_now_ms();
    if(v.state==ZUS_COMPLETE && now>=s.finish_ms && now-s.finish_ms>=3000) v.state=ZUS_READY;
    if(v.state!=ZUS_TRANSFER && v.state!=ZUS_FINALIZING && v.state!=ZUS_COMPLETE)return v;
    v.direction=s.dir==DIR_TO_PC?ZUD_TO_PC:s.dir==DIR_TO_SWITCH?ZUD_TO_SWITCH:ZUD_COPY;
    memcpy(v.name,s.name,sizeof(v.name));
    v.name[sizeof(v.name)-1]=0;
    v.done=s.done;v.received=s.received;v.total=s.total;
    if(now>s.start_ms)v.elapsed_ms=now-s.start_ms;
    v.mib_s=status_xfer_rate(&s,now)/1048576.;
    v.eta_seconds=status_eta_seconds(&s,now);
    return v;
}
