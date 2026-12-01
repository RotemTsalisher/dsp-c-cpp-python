#include <stdio.h>
#include "DSPProductionLib.h"

buffer_messege_t push_sample(spsc_audio_ring_t* audio_ring_buffer, float sample) {
    
    if(!(audio_ring_buffer)) return PUSH_FAIL_BUFFER_NULL;
    if(audio_ring_buffer->w == audio_ring_buffer->r) return PUSH_FAIL_BUFFER_FULL; // buffer is full
    if(audio_ring_buffer->w >= audio_ring_buffer->capacity) return BUFFER_INDEXING_OVERFLOW;

    audio_ring_buffer->buffer[audio_ring_buffer->w] = sample;
    audio_ring_buffer->r = audio_ring_buffer->w;

    audio_ring_buffer->w++;
    audio_ring_buffer->w &= (audio_ring_buffer->capacity - 1);
    return PUSH_SUCSESS;
};


buffer_messege_t pop_sample(spsc_audio_ring_t* audio_ring_buffer, float* sample);