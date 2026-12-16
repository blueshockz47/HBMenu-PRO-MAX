#ifndef PRISM_AUDIO_HOST_STUB_H
#define PRISM_AUDIO_HOST_STUB_H
#include <stdint.h>
#include <stddef.h>

typedef uint32_t Result, u32;
#define R_FAILED(x) ((x)!=0)
typedef enum { PcmFormat_Int16=2 } PcmFormat;
typedef struct AudioOutBuffer {
    struct AudioOutBuffer *next;
    void *buffer;
    uint64_t buffer_size, data_size, data_offset;
} AudioOutBuffer;

Result audoutInitialize(void);
void audoutExit(void);
Result audoutStartAudioOut(void);
Result audoutStopAudioOut(void);
Result audoutAppendAudioOutBuffer(AudioOutBuffer *Buffer);
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer **Buffer, u32 *count);
u32 audoutGetSampleRate(void);
u32 audoutGetChannelCount(void);
PcmFormat audoutGetPcmFormat(void);
void armDCacheFlush(void *addr,size_t len);
#endif
