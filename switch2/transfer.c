/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "../common/common.h"
#include "transfer.h"
#include "org_menu.h"
#include "liquid_glass.h"
#include "zilla_usb.h"
#include "third_party/zilla_ftpd/ftp.h"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <inttypes.h>
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>

enum { FTP_OFF,FTP_STARTING,FTP_LISTENING,FTP_STOPPING,FTP_STOPPED,FTP_FAILED };
static atomic_int ftp_phase;
static atomic_bool ftp_stop;
static atomic_uint ftp_clients;
static _Atomic uint64_t ftp_in,ftp_out;
static pthread_t ftp_thread;
static bool ftp_thread_live;
static char ftp_pass[20],ftp_ip[16],ftp_error[120];
static void ftp_failed(const char *error,int code){
    snprintf(ftp_error,sizeof(ftp_error),"%s (0x%X)",error,(unsigned int)code);
    atomic_store(&ftp_phase,FTP_FAILED);
}
static int page,usb_started;
static const char *notice;

void console_init(void){}
void console_set_status(const char *fmt,...){(void)fmt;}
void console_print(const char *fmt,...){(void)fmt;}
void debug_print(const char *fmt,...){(void)fmt;}
void console_render(void){}
void ftpvita_metrics_client(int delta){
    if(delta>0)atomic_fetch_add(&ftp_clients,1);
    else if(atomic_load(&ftp_clients))atomic_fetch_sub(&ftp_clients,1);
}
void ftpvita_metrics_bytes(uint64_t bytes,int upload){
    if(upload)atomic_fetch_add(&ftp_in,bytes);else atomic_fetch_add(&ftp_out,bytes);
}
void ftpvita_metrics_failure(void){}
void ftpvita_transfer_event(const char *tag,uint64_t offset,uint64_t size,int error){
    (void)tag;(void)offset;(void)size;(void)error;
}
static void *ftp_worker(void *arg){
    (void)arg;
    // NetLoader initializes sockets and NIFM for the lifetime of hbmenu.
    // libounce rejects re-registering the socket device in the same process.
    uint32_t ipv4=0;
    const Result rc=nifmGetCurrentIpAddress(&ipv4);
    if(R_FAILED(rc)||!ipv4){
        ftp_failed("Could not read the Switch IPv4 address",rc);
        return NULL;
    }
    const uint32_t ip=ntohl(ipv4);
    if((ip>>24)!=10 && (ip>>20)!=0xac1 && (ip>>16)!=0xc0a8 && (ip>>16)!=0xa9fe){
        ftp_failed("FTP requires a private local IPv4 address",0);
        return NULL;
    }
    const struct in_addr addr={.s_addr=ipv4};
    if(!inet_ntop(AF_INET,&addr,ftp_ip,sizeof(ftp_ip))){
        ftp_failed("Could not format the FTP address",errno);
        return NULL;
    }
    ftp_set_transfer_password(ftp_pass);
    if(ftp_init_on_ipv4(ipv4)){
        const int error=errno;
        ftp_set_transfer_password(NULL);
        ftp_failed(error==EADDRINUSE?"FTP port 1337 is already in use":"Could not open the FTP listener",error);
        return NULL;
    }
    bool power=R_SUCCEEDED(appletSetMediaPlaybackState(true));
    int expected=FTP_STARTING;
    atomic_compare_exchange_strong(&ftp_phase,&expected,FTP_LISTENING);
    bool failed=false;
    int loop_error=0;
    while(!atomic_load(&ftp_stop)){
        if(ftp_loop()!=LOOP_CONTINUE){failed=true;loop_error=errno;break;}
        svcSleepThread(1000000);
    }
    ftp_exit();
    ftp_set_transfer_password(NULL);
    if(power)appletSetMediaPlaybackState(false);
    if(failed)ftp_failed("FTP listener stopped responding",loop_error);
    else atomic_store(&ftp_phase,FTP_STOPPED);
    return NULL;
}
static void ftp_join(void){
    if(ftp_thread_live){pthread_join(ftp_thread,NULL);ftp_thread_live=false;}
}
static bool ftp_start(void){
    ftp_join();
    snprintf(ftp_pass,sizeof(ftp_pass),"%016" PRIx64,(uint64_t)randomGet64());
    atomic_store(&ftp_clients,0);atomic_store(&ftp_in,0);atomic_store(&ftp_out,0);
    atomic_store(&ftp_stop,false);atomic_store(&ftp_phase,FTP_STARTING);
    pthread_attr_t attr;
    int rc=pthread_attr_init(&attr);
    if(!rc){
        rc=pthread_attr_setstacksize(&attr,384*1024);
        if(!rc)rc=pthread_create(&ftp_thread,&attr,ftp_worker,NULL);
        pthread_attr_destroy(&attr);
    }
    if(rc){ftp_failed("Could not start the FTP worker",rc);return false;}
    ftp_thread_live=true;return true;
}
bool hbTransferOpen(int kind){
    if(page||(kind!=HB_TRANSFER_USB&&kind!=HB_TRANSFER_FTP)||!menuTransportIdle())return false;
    menuOrgSuspendForTransfer();
    page=kind;usb_started=0;notice=NULL;
    atomic_store(&ftp_phase,FTP_OFF);
    return true;
}
bool hbTransferShowing(void){return page!=0;}
static void closePage(void){
    hbTransferShutdown();
    menuOrgReturnFromTransfer();
}
void hbTransferInput(int action){
    if(!page)return;
    notice=NULL;
    if(page==HB_TRANSFER_USB){
        const int state=zillaUsbView().state;
        if(!usb_started||state==ZUS_EJECTED||state==ZUS_ERROR){
            if(action==HB_TRANSFER_BACK){closePage();return;}
            if(action==HB_TRANSFER_ACTIVATE){
                usb_started=1;
                if(!zillaUsbStart())notice="USBDirect could not start.";
            }
        }else if(action==HB_TRANSFER_CANCEL){
            if(!zillaUsbRequestCancel())notice="No active transfer to cancel.";
        }else if(action==HB_TRANSFER_ACTIVATE||action==HB_TRANSFER_BACK){
            if(state!=ZUS_EJECTING&&!zillaUsbRequestEject())notice="USB is busy. Finish the copy before ejecting.";
        }
        return;
    }
    const int phase=atomic_load(&ftp_phase);
    if(phase==FTP_OFF||phase==FTP_STOPPED||phase==FTP_FAILED){
        if(action==HB_TRANSFER_BACK){closePage();return;}
        if(action==HB_TRANSFER_ACTIVATE&&!ftp_start())notice="The FTP worker could not start.";
    }else if(action==HB_TRANSFER_ACTIVATE||action==HB_TRANSFER_BACK){
        if(phase==FTP_STOPPING)return;
        if(atomic_load(&ftp_clients)){notice="Disconnect your FTP client first so active files can finish.";return;}
        int expected=phase;
        if(atomic_compare_exchange_strong(&ftp_phase,&expected,FTP_STOPPING))
            atomic_store(&ftp_stop,true);
    }
}
/* Shared by the artwork and the touch hit map. No change to transfer actions. */
enum { TRANSFER_PRIMARY_X=306, TRANSFER_SECONDARY_X=692, TRANSFER_BUTTON_Y=525,
       TRANSFER_PRIMARY_W=284, TRANSFER_SECONDARY_W=283, TRANSFER_BUTTON_H=51 };
void hbTransferTouch(int x,int y){
    if(y<TRANSFER_BUTTON_Y||y>=TRANSFER_BUTTON_Y+TRANSFER_BUTTON_H)return;
    if(x>=TRANSFER_PRIMARY_X&&x<TRANSFER_PRIMARY_X+TRANSFER_PRIMARY_W)hbTransferInput(HB_TRANSFER_ACTIVATE);
    else if(x>=TRANSFER_SECONDARY_X&&x<TRANSFER_SECONDARY_X+TRANSFER_SECONDARY_W)hbTransferInput(HB_TRANSFER_BACK);
}
static void drawTransferButton(int x,int width,const char *label,bool primary){
    if(primary)glassDockFocus(x,TRANSFER_BUTTON_Y,width,TRANSFER_BUTTON_H);
    else glassTile(x,TRANSFER_BUTTON_Y,width,TRANSFER_BUTTON_H,false);
#ifdef HB_PRISM_V2
    const int padding=14;
    const unsigned available=width-2*padding;
    unsigned font=interuimedium20;
    uint32_t measured=0;
    GetTextDimensions(font,label,&measured,NULL);
    if(measured>available){
        font=interuiregular18;
        GetTextDimensions(font,label,&measured,NULL);
    }
    const int left=measured<=available?x+(width-(int)measured)/2:x+padding;
    // Center in both boxes on the same baseline; fit the label before drawing.
    DrawPrismLabel(font,left,TRANSFER_BUTTON_Y+33,themeCurrent.textColor,label,x+width-padding-left);
#else
    DrawText(interuimedium20,x+(primary?21:23),TRANSFER_BUTTON_Y+32,themeCurrent.textColor,label);
#endif
}
static void line(int y,const char *s){
    DrawTextTruncate(interuiregular18,286,y,themeCurrent.textColor,s,701,"...");
}
void hbTransferDraw(void){
    glassBackdrop();
    glassDialog(258,126,764,478,380,false,0);
    DrawText(interuimedium30,286,186,themeCurrent.textColor,
             page==HB_TRANSFER_USB?"USBDirect":"Zilla FTP");
    char text[164];
    const char *button=NULL;
    if(page==HB_TRANSFER_USB){
        ZillaUsbView v=zillaUsbView();
        const int s=v.state;
        line(224,"Connect the computer to the bottom USB-C port.");
        switch(s){
            case ZUS_OFF:case ZUS_ERROR:
                line(270,s==ZUS_ERROR?"USBDirect setup failed. You can try again.":"USBDirect is off.");
                button="A   Enable USBDirect";break;
            case ZUS_STARTING:line(270,"Starting USBDirect…");button="A   Safely eject";break;
            case ZUS_WAITING:line(270,"Waiting for a USB connection.");button="A   Safely eject";break;
            case ZUS_LINK:case ZUS_READY:line(270,"USB connected. Open the device on your computer.");button="A   Safely eject";break;
            case ZUS_EJECTING:line(270,"Ejecting… Keep the cable connected.");button="Ejecting…";break;
            case ZUS_EJECTED:line(270,"Safe to unplug USB.");button="A   Reconnect";break;
            default:
                line(270,s==ZUS_COMPLETE?"File complete.":s==ZUS_FINALIZING?"Finalizing…":"File transfer in progress.");
                line(305,v.name);
                snprintf(text,sizeof(text),"%.2f / %.2f MiB   •   %.1f MiB/s",
                         v.done/1048576.0,v.total/1048576.0,v.mib_s);
                line(340,text);
                if(v.eta_seconds!=UINT64_MAX){
                    snprintf(text,sizeof(text),"ETA: %" PRIu64 " s",v.eta_seconds);line(370,text);
                }
                line(400,"Y  Cancel transfer");button="A   Safely eject";break;
        }
    }else{
        const int phase=atomic_load(&ftp_phase);
        line(224,"Plain FTP. Use only on a trusted local network.");
        if(phase==FTP_LISTENING){
            snprintf(text,sizeof(text),"Host: %s   Port: %d",ftp_ip,FTP_LISTEN_PORT);line(272,text);
            snprintf(text,sizeof(text),"Username: hbmenu   Password: %s",ftp_pass);line(310,text);
            snprintf(text,sizeof(text),"%u clients   ↑ %.1f MiB   ↓ %.1f MiB",
                     atomic_load(&ftp_clients),atomic_load(&ftp_in)/1048576.0,atomic_load(&ftp_out)/1048576.0);
            line(351,text);line(387,"Disconnect the FTP client before stopping the server.");
        }else{
            line(271,phase==FTP_STARTING?"Starting FTP…":phase==FTP_STOPPING?"Stopping FTP…":
                 phase==FTP_FAILED?ftp_error:"FTP is off.");
        }
        button=phase==FTP_LISTENING||phase==FTP_STARTING?"A   Stop FTP":phase==FTP_STOPPING?"Stopping…":"A   Start FTP";
    }
    if(notice)line(460,notice);
    drawTransferButton(TRANSFER_PRIMARY_X,TRANSFER_PRIMARY_W,button,true);
    drawTransferButton(TRANSFER_SECONDARY_X,TRANSFER_SECONDARY_W,"B   Back / Stop",false);
}
void hbTransferShutdown(void){
    if(!page)return;
    if(page==HB_TRANSFER_USB)zillaUsbStop();
    else{
        atomic_store(&ftp_stop,true);ftp_join();
        memset(ftp_pass,0,sizeof(ftp_pass));
    }
    page=0;usb_started=0;
}
