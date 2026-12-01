#ifndef __DSP__PRODUCTION__LIB__H
#define __DSP__PRODUCTION__LIB__H

#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <stdint.h>

struct SpscAudioRing {
    float *buffer;
    volatile uint32_t r, w;
    uint32_t capacity;
};

enum BufferMessege {
    PUSH_SUCSESS,
    PUSH_FAIL_BUFFER_FULL,
    PUSH_FAIL_BUFFER_NULL,
    BUFFER_INDEXING_OVERFLOW
};

typedef struct SpscAudioRing spsc_audio_ring_t;
typedef enum BufferMessege   buffer_messege_t;

buffer_messege_t push_sample(spsc_audio_ring_t* audio_ring_buffer, float sample);
buffer_messege_t pop_sample(spsc_audio_ring_t* audio_ring_buffer, float* sample);

#endif