#ifndef __CIRCULAR__BUFFERS__H
#define __CIRCULAR__BUFFERS__H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct CircularBuffer {
    float *data;
    uint32_t head, tail;
    uint32_t capacity;
};

struct WriteSpan {
    float *ptr;
    uint32_t len;
};

struct ReadSpan {
    const float *ptr;
    uint32_t len;
};

typedef struct CircularBuffer circular_buffer_t;
typedef struct WriteSpan write_span_t;
typedef struct ReadSpan read_span_t;

/* exposed */
circular_buffer_t* circular_buffer_init(uint32_t capacity_);
uint32_t circular_buffer_push(circular_buffer_t* circular_buffer, float sample);
uint32_t circular_buffer_pop(circular_buffer_t* circular_buffer, float* sample);
uint32_t circular_buffer_is_full(circular_buffer_t* circular_buffer);
uint32_t circular_buffer_is_empty(circular_buffer_t* circular_buffer);
uint32_t circular_buffer_size(circular_buffer_t* circular_buffer);
uint32_t circular_buffer_free(circular_buffer_t* circular_buffer);
void ring_peek(circular_buffer_t *q, uint32_t offset, float* out);
write_span_t ring_claim_write(circular_buffer_t *q);
void ring_commit_write(circular_buffer_t *q, uint32_t count);
read_span_t ring_claim_read(const circular_buffer_t *q);
void ring_release_read(circular_buffer_t *q, uint32_t count);
uint32_t ring_write(circular_buffer_t *q, const float* src, uint32_t count);
uint32_t ring_read(circular_buffer_t *q, float* dst, uint32_t count);

#endif