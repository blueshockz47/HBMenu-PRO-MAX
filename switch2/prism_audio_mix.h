#ifndef HBMENU_PRISM_AUDIO_MIX_H
#define HBMENU_PRISM_AUDIO_MIX_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { PRISM_AUDIO_RATE = 48000, PRISM_VOICE_COUNT = 6 };
typedef struct {
    uint32_t phase, step, age, hold, attack, total;
    int16_t gain;
    int8_t pan;
    uint8_t patch;
} PrismVoice;
typedef struct {
    PrismVoice voices[PRISM_VOICE_COUNT];
    uint32_t cursor, noteIndex, clickAge, clickPhase, clickFrames;
    unsigned musicVolume, clickVolume;
    bool music, clicks, confirm;
} PrismAudioMix;

void prismMixReset(PrismAudioMix *mix);
void prismMixSettings(PrismAudioMix *mix, bool musicEnabled, unsigned musicVolume,
                      bool clicksEnabled, unsigned clickVolume);
void prismMixClick(PrismAudioMix *mix, bool confirm);
void prismMixRender(PrismAudioMix *mix, int16_t *stereo, size_t frames);
size_t prismMixLoopFrames(void);
#endif
