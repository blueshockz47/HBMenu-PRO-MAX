#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "switch.h"
#include "../../switch2/prism_audio.h"
#include "../../switch2/prism_audio_mix.h"

static unsigned opens, starts, stops, exits, writes, releases, ready, flushes;
static AudioOutBuffer *out[3];
static bool failOpen, failSubmit, invalidRate;

Result audoutInitialize(void){opens++; return failOpen ? 1u : 0u;}
void audoutExit(void){exits++; ready=0;}
Result audoutStartAudioOut(void){starts++; return 0;}
Result audoutStopAudioOut(void){stops++; return 0;}
u32 audoutGetSampleRate(void){return invalidRate ? 44100u : PRISM_AUDIO_RATE;}
u32 audoutGetChannelCount(void){return 2;}
PcmFormat audoutGetPcmFormat(void){return PcmFormat_Int16;}
void armDCacheFlush(void *addr,size_t bytes)
{
    assert(((uintptr_t)addr & 4095u)==0 && bytes==4096);
    flushes++;
}
Result audoutAppendAudioOutBuffer(AudioOutBuffer *b)
{
    if (failSubmit) return 1;
    assert(ready<3 && b->data_size==4096 && b->buffer_size==4096);
    assert(b->data_offset==0 && b->next==NULL && b->buffer!=NULL);
    out[ready++]=b;
    writes++;
    return 0;
}
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer **b,u32 *count)
{
    if (releases && ready) {
        *b=out[0]; *count=1; releases--; ready--;
        memmove(out,out+1,ready*sizeof(out[0]));
    } else {
        *b=NULL; *count=0;
    }
    return 0;
}
static bool nonzero(const int16_t *samples,size_t count)
{
    for (size_t i=0;i<count;i++) if (samples[i]) return true;
    return false;
}

static void test_lifecycle(void)
{
    prismAudioUpdate(false,false,0,false,0);
    prismAudioClick(true);
    assert(opens==0 && starts==0 && writes==0);
    prismAudioUpdate(false,false,0,true,35);
    assert(opens==1 && starts==0 && writes==0);
    prismAudioClick(false);
    assert(starts==1 && writes==3);
    assert(nonzero(out[0]->buffer,2048));
    releases=2;
    prismAudioUpdate(false,false,0,true,35);
    assert(ready==3 && writes==5);
    prismAudioUpdate(true,true,80,true,80);
    assert(stops==1 && exits==1 && ready==0);
    prismAudioClick(true);
    assert(writes==5);
    prismAudioUpdate(false,true,80,true,80);
    assert(opens==2 && starts==2 && writes==8);
    prismAudioShutdown();
    assert(stops==2 && exits==2);
    failOpen=true;
    for (unsigned i=0;i<100;i++) prismAudioUpdate(false,true,40,false,0);
    assert(opens==3 && prismAudioUnavailable());
    failOpen=false;
    prismAudioUpdate(false,false,0,false,0);
    invalidRate=true;
    prismAudioUpdate(false,true,50,false,0);
    assert(opens==4 && starts==2 && exits==3 && prismAudioUnavailable());
    invalidRate=false;
    prismAudioUpdate(false,false,0,false,0);
    failSubmit=true;
    prismAudioUpdate(false,true,50,false,0);
    assert(opens==5 && starts==2 && exits==4 && prismAudioUnavailable());
    failSubmit=false;
    prismAudioShutdown();
    assert(!prismAudioUnavailable() && flushes==writes+1);
    puts("PASS default-off, lazy click startup, bounded release/pump, suspend/resume and failures");
}

static void test_audio(const char *pcm_path)
{
    PrismAudioMix mix;
    int16_t pair[2048], click[8192];
    prismMixReset(&mix);
    prismMixRender(&mix,pair,1024);
    assert(!nonzero(pair,2048));
    prismMixSettings(&mix,true,35,false,0);
    prismMixClick(&mix,true);
    assert(mix.clickFrames==0);
    const size_t frames=prismMixLoopFrames();
    FILE *f=pcm_path ? fopen(pcm_path,"wb") : NULL;
    if (pcm_path) assert(f);
    int peak=0; uint64_t total=0; int16_t first[2]={0},last[2]={0};
    for (size_t at=0;at<frames;at+=1024) {
        size_t remain=frames-at;
        size_t slice=remain>1024 ? 1024 : remain;
        prismMixRender(&mix,pair,slice);
        if (!at) { first[0]=pair[0]; first[1]=pair[1]; }
        if (at+slice==frames) {
            last[0]=pair[slice*2-2]; last[1]=pair[slice*2-1];
        }
        for (size_t i=0;i<2*slice;i++) {
            int v=abs(pair[i]);
            if (v>peak) peak=v;
            total+=(uint64_t)v;
        }
        if (f) assert(fwrite(pair,sizeof(pair[0]),2*slice,f)==2*slice);
    }
    if (f) fclose(f);
    assert(total>frames*50 && peak<3000);
    assert(abs(first[0]-last[0])<8 && abs(first[1]-last[1])<8);
    assert(mix.cursor==0 && mix.noteIndex==0);
    prismMixRender(&mix,pair,1024);
    assert(first[0]==pair[0] && first[1]==pair[1]);
    prismMixSettings(&mix,false,0,true,45);
    prismMixClick(&mix,false);
    prismMixClick(&mix,true); // confirms can replace a pending lower-priority tick
    assert(mix.confirm);
    prismMixRender(&mix,click,4096);
    assert(nonzero(click,4608) && !nonzero(click+4608,8192-4608));
    prismMixSettings(&mix,true,0,true,0);
    prismMixClick(&mix,true);
    prismMixRender(&mix,pair,1024);
    assert(!nonzero(pair,2048));
    printf("PASS deterministic %zu-frame stereo loop, peak %d at 35%%, zero mute, click bounds\n",frames,peak);
}

int main(int argc,char **argv)
{
    test_lifecycle();
    test_audio(argc>1 ? argv[1] : NULL);
    return 0;
}
