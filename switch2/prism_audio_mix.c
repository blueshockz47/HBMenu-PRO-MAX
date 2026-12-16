#include "prism_audio_mix.h"
#include <string.h>

typedef struct {
    uint32_t begin, step, hold, attack, total;
    int16_t gain;
    int8_t pan;
    uint8_t patch;
} PrismNote;
#include "prism_score.inc"

static int32_t tone(uint32_t phase, unsigned patch)
{
    const unsigned i = phase >> 24;
    const unsigned part = (phase >> 16) & 255u;
    return (prism_wave[patch][i]*(int32_t)(256-part) +
            prism_wave[patch][(i+1)&255u]*(int32_t)part)/256;
}

static int16_t clamp16(int32_t value)
{
    if (value > INT16_MAX) return INT16_MAX;
    if (value < INT16_MIN) return INT16_MIN;
    return (int16_t)value;
}

void prismMixReset(PrismAudioMix *mix)
{
    memset(mix, 0, sizeof(*mix));
}

void prismMixSettings(PrismAudioMix *mix, bool musicEnabled, unsigned musicVolume,
                      bool clicksEnabled, unsigned clickVolume)
{
    const bool music = musicEnabled && musicVolume > 0;
    const bool clicks = clicksEnabled && clickVolume > 0;
    mix->music = music;
    mix->clicks = clicks;
    mix->musicVolume = musicVolume > 100 ? 100 : musicVolume;
    mix->clickVolume = clickVolume > 100 ? 100 : clickVolume;
    if (!music) {
        mix->cursor = mix->noteIndex = 0;
        memset(mix->voices, 0, sizeof(mix->voices));
    }
    if (!clicks) mix->clickFrames = mix->clickAge = 0;
}

void prismMixClick(PrismAudioMix *mix, bool confirm)
{
    if (!mix->clicks) return;
    if (mix->clickFrames > mix->clickAge && (!confirm || mix->confirm)) return;
    mix->confirm = confirm;
    mix->clickAge = 0;
    mix->clickPhase = 0;
    mix->clickFrames = confirm ? 2304u : 1248u;
}

static void start_notes(PrismAudioMix *mix)
{
    while (mix->noteIndex < sizeof(prism_score)/sizeof(prism_score[0]) &&
           prism_score[mix->noteIndex].begin == mix->cursor) {
        const PrismNote *note = &prism_score[mix->noteIndex++];
        unsigned i;
        for (i=0;i<PRISM_VOICE_COUNT;i++) {
            if (mix->voices[i].age >= mix->voices[i].total) break;
        }
        // The generator checks the peak score polyphony against this cap.
        if (i==PRISM_VOICE_COUNT) continue;
        mix->voices[i] = (PrismVoice){ .step=note->step, .hold=note->hold,
            .attack=note->attack, .total=note->total, .gain=note->gain,
            .pan=note->pan, .patch=note->patch };
    }
}

static void music_sample(PrismAudioMix *mix, int32_t *l, int32_t *r)
{
    start_notes(mix);
    for (unsigned i=0;i<PRISM_VOICE_COUNT;i++) {
        PrismVoice *v=&mix->voices[i];
        if (v->age>=v->total) continue;
        int32_t env=32767;
        if (v->age<v->attack)
            env=(int32_t)(v->age*32767u/v->attack);
        else if (v->age>=v->hold) {
            uint32_t ending=v->total-v->hold;
            env=(int32_t)((v->total-v->age-1u)*32767u/ending);
        } else if (v->patch==0) {
            // Strike decays softly; held background pad is deliberately flatter.
            env-=(int32_t)((v->age-v->attack)*11700u/(v->hold-v->attack));
        }
        if (v->patch==0 && v->age>=v->hold)
            env=env*21067/32767;
        int32_t x=tone(v->phase,v->patch)*env/32767;
        x=x*v->gain/32767;
        *l+=x*(100-v->pan)/100;
        *r+=x*(100+v->pan)/100;
        v->phase+=v->step;
        v->age++;
    }
    *l=*l*(int32_t)mix->musicVolume/100;
    *r=*r*(int32_t)mix->musicVolume/100;
    if (++mix->cursor==PRISM_LOOP_FRAMES) {
        mix->cursor=mix->noteIndex=0;
        memset(mix->voices, 0, sizeof(mix->voices));
    }
}

static int32_t click_sample(PrismAudioMix *mix)
{
    if (!mix->clicks || mix->clickAge>=mix->clickFrames) return 0;
    const unsigned age=mix->clickAge++;
    const unsigned release=mix->clickFrames-age-1u;
    const unsigned attack=age<144u ? age : 144u;
    const unsigned decay=release*32767u/mix->clickFrames;
    // Quiet two-tone confirm and low descending tick; only one click voice.
    const uint32_t initial=mix->confirm ? 49213167u : 59055800u;
    const uint32_t step=mix->confirm ?
        (age<800u ? initial : 65766687u) :
        (initial-age*10400u);
    mix->clickPhase+=step;
    int32_t wave=tone(mix->clickPhase,0);
    wave=wave*(int32_t)decay/32767;
    wave=wave*(int32_t)attack/144;
    wave=wave*(mix->confirm ? 2050 : 1350)/32767;
    return wave*(int32_t)mix->clickVolume/100;
}

void prismMixRender(PrismAudioMix *mix, int16_t *stereo, size_t frames)
{
    for (size_t i=0;i<frames;i++) {
        int32_t l=0,r=0;
        if (mix->music) music_sample(mix,&l,&r);
        const int32_t c=click_sample(mix);
        stereo[2*i]=clamp16(l+c);
        stereo[2*i+1]=clamp16(r+c);
    }
}

size_t prismMixLoopFrames(void)
{
    return PRISM_LOOP_FRAMES;
}
