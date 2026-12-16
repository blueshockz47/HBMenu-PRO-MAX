#include "prism_audio.h"
#include "prism_audio_mix.h"
#include <string.h>
#include <switch.h>

enum { PRISM_AUDIO_BUFFERS = 3, PRISM_AUDIO_FRAMES = 1024 };
static int16_t pcm[PRISM_AUDIO_BUFFERS][PRISM_AUDIO_FRAMES*2]
    __attribute__((aligned(0x1000)));
static AudioOutBuffer buffers[PRISM_AUDIO_BUFFERS];
static bool queued[PRISM_AUDIO_BUFFERS];
static bool opened, playing, attempted, requested;
static PrismAudioMix mix;

static void close_audio(void)
{
    if (opened) {
        if (playing) audoutStopAudioOut();
        audoutExit();
    }
    opened=playing=false;
    memset(queued,0,sizeof(queued));
    prismMixReset(&mix);
}

static bool open_audio(void)
{
    if (R_FAILED(audoutInitialize())) return false;
    opened=true;
    if (audoutGetSampleRate()!=PRISM_AUDIO_RATE || audoutGetChannelCount()!=2 ||
        audoutGetPcmFormat()!=PcmFormat_Int16) {
        close_audio();
        return false;
    }
    memset(buffers,0,sizeof(buffers));
    for (unsigned i=0;i<PRISM_AUDIO_BUFFERS;i++) {
        buffers[i].buffer=pcm[i];
        buffers[i].buffer_size=sizeof(pcm[i]);
        buffers[i].data_size=sizeof(pcm[i]);
    }
    return true;
}

static bool submit(unsigned i)
{
    prismMixRender(&mix,pcm[i],PRISM_AUDIO_FRAMES);
    armDCacheFlush(pcm[i],sizeof(pcm[i]));
    if (R_FAILED(audoutAppendAudioOutBuffer(&buffers[i]))) return false;
    queued[i]=true;
    return true;
}

static bool pump(void)
{
    if (playing) {
        // libnx returns at most one released buffer per call. Never wait here.
        for (unsigned step=0;step<PRISM_AUDIO_BUFFERS;step++) {
            AudioOutBuffer *released=NULL;
            u32 count=0;
            if (R_FAILED(audoutGetReleasedAudioOutBuffer(&released,&count))) return false;
            if (!count) break;
            bool matched=false;
            for (unsigned i=0;i<PRISM_AUDIO_BUFFERS;i++) {
                if (released==&buffers[i]) {
                    queued[i]=false;
                    matched=true;
                    break;
                }
            }
            if (!matched) return false;
        }
    }
    if (!playing && !mix.music && mix.clickAge>=mix.clickFrames) return true;
    for (unsigned i=0;i<PRISM_AUDIO_BUFFERS;i++) {
        if (!queued[i] && !submit(i)) return false;
    }
    if (!playing) {
        if (R_FAILED(audoutStartAudioOut())) return false;
        playing=true;
    }
    return true;
}

void prismAudioUpdate(bool suspended, bool musicEnabled, unsigned musicVolume,
                      bool clicksEnabled, unsigned clickVolume)
{
    requested=!suspended && ((musicEnabled && musicVolume) || (clicksEnabled && clickVolume));
    if (!requested) {
        if (opened) close_audio();
        attempted=false;
        return;
    }
    if (!attempted) {
        attempted=true;
        if (!open_audio()) return;
    }
    if (!opened) return;
    prismMixSettings(&mix,musicEnabled,musicVolume,clicksEnabled,clickVolume);
    if (!pump()) close_audio();
}

void prismAudioClick(bool confirm)
{
    if (!requested || !opened) return;
    prismMixClick(&mix,confirm);
    // In click-only mode the first click brings up the device; no wait.
    if (!playing && !pump()) close_audio();
}

bool prismAudioUnavailable(void)
{
    return requested && attempted && !opened;
}

void prismAudioShutdown(void)
{
    close_audio();
    attempted=requested=false;
}
