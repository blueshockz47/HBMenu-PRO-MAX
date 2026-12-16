#ifndef HBMENU_PRISM_AUDIO_H
#define HBMENU_PRISM_AUDIO_H
#include <stdbool.h>

// Single menu-thread API. Call with suspended=true before heavy/network/USB work.
void prismAudioUpdate(bool suspended, bool musicEnabled, unsigned musicVolume,
                      bool clicksEnabled, unsigned clickVolume);
void prismAudioClick(bool confirm);
void prismAudioShutdown(void);
bool prismAudioUnavailable(void);
#endif
