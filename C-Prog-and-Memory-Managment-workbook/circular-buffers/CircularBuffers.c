#include <stdio.h>
#include "CircularBuffers.h"

#define OVERRIDE_OLDEST_POLICY
#define CAPACITY_AD_POWER_OF_TWO

/* un-exposed functions */

static inline uint32_t is_power_of_two(uint32_t n) {
    return (n != 0) && ((n & (n - 1)) == 0);
};

static inline uint32_t next_idx_power_of_two(circular_buffer_t* circular_buffer, uint32_t idx) {
    return (idx + 1) & (circular_buffer->capacity - 1);
};

static uint32_t next_index(circular_buffer_t* circular_buffer, uint32_t idx) {
    
    if(!(circular_buffer)) return 0;

    if(is_power_of_two(circular_buffer->capacity)) {
        return next_idx_power_of_two(circular_buffer, idx);
    };

    return ( ((idx + 1) == circular_buffer->capacity) ? 0 : (idx + 1) );
};

circular_buffer_t* circular_buffer_init(uint32_t capacity_) {
    
    circular_buffer_t* new = (circular_buffer_t*)malloc(sizeof(circular_buffer_t));
    if(!(new)) return NULL;

    if(capacity_ == 0) {
        free(new);
        return NULL;
    };

    new->capacity = capacity_;
    new->data = (float*)malloc(sizeof(float) * capacity_);
    if(!(new->data)) {
        free(new);
        return NULL;
    };

    new->head = 0;
    new->tail = 0;
    return new;
};

uint32_t circular_buffer_push(circular_buffer_t* circular_buffer, float sample) {
    
    if(!(circular_buffer)) return 1;
    if(!(circular_buffer->data)) return 1;

#ifndef OVERRIDE_OLDEST_POLICY
    if(!(circular_buffer_is_full(circular_buffer))) {
        circular_buffer->data[circular_buffer->head] = sample;
        circular_buffer->head = next_index(circular_buffer, circular_buffer->head);
        return 0;
    }
    
    return 1;

#else
    if(circular_buffer_is_full(circular_buffer)) {
        circular_buffer->tail = next_index(circular_buffer, circular_buffer->tail);
    };    
    circular_buffer->data[circular_buffer->head] = sample;
    circular_buffer->head = next_index(circular_buffer, circular_buffer->head);
    return 0;
#endif 
};

uint32_t circular_buffer_pop(circular_buffer_t* circular_buffer, float* sample) {
    if(!(circular_buffer) || !(circular_buffer->data)) return 1;
    if(circular_buffer_is_empty(circular_buffer)) return 1;

    *sample = circular_buffer->data[circular_buffer->tail];
    circular_buffer->tail = next_index(circular_buffer, circular_buffer->tail);
    return 0;
};

uint32_t circular_buffer_is_full(circular_buffer_t* circular_buffer) {
    if(!(circular_buffer)) return 1;
    return (next_index(circular_buffer, circular_buffer->head) == (circular_buffer->tail));
};

uint32_t circular_buffer_is_empty(circular_buffer_t* circular_buffer) {
    return (circular_buffer->head == circular_buffer->tail);
};

uint32_t circular_buffer_size(circular_buffer_t* circular_buffer) {
    
    if(!(circular_buffer)) return 0;

    if(circular_buffer->head >= circular_buffer->tail) {
        return (circular_buffer->head - circular_buffer->tail);
    }
    return (circular_buffer->capacity - circular_buffer->tail + circular_buffer->head);

};

uint32_t circular_buffer_free(circular_buffer_t* circular_buffer) {
    if(!(circular_buffer)) return 0;

    return circular_buffer->capacity  - 1 - circular_buffer_size(circular_buffer);
};

void ring_peek(circular_buffer_t *q, uint32_t offset, float *out) {
    
    if(!(q) || !(q->data) || !(out)) return;

    if(offset >= circular_buffer_size(q)) return;

    uint32_t idx = (q->tail + offset) < q->capacity ? (q->tail + offset) : (q->tail + offset - q->capacity);
    *out = q->data[idx];
};

uint32_t ring_write(circular_buffer_t *q, const float* src, uint32_t count) {

    if(!(q) || !(q->data) || !(src)) return 0;

    if(count == 0) return 0;

    uint32_t n = count < circular_buffer_free(q) ? count : circular_buffer_free(q);
    uint32_t first = n;
    uint32_t to_end = q->capacity - q->head;

    if(first > to_end) {
        first = to_end;
    };

    memcpy(&q->data[q->head], src, first * sizeof(float));
    memcpy(&q->data[0], &src[first], (n - first) * sizeof(float));
    q->head = (q->head + n) % q->capacity;
    return n;
};

uint32_t ring_read(circular_buffer_t *q, float* dst, uint32_t count) {
    if(!(q) || !(q->data) || !(dst)) return 0;

    if(count == 0) return 0;

    uint32_t n = (count < circular_buffer_size(q)) ? count : circular_buffer_size(q);
    uint32_t first = n;
    uint32_t to_end = (q->tail > q->head) ? (q->capacity - q->tail) : (q->head - q->tail);
    if(first > to_end) {
        first = to_end;
    };

    memcpy(dst, &q->data[q->tail], first * sizeof(float));
    memcpy(&(dst[first]), &q->data[0], (n - first)*sizeof(float));
    q->tail = (q->tail + n) % q->capacity;

    return n;
}

write_span_t ring_claim_write(circular_buffer_t *q) {

    if(!(q) || !(q->data)) return (write_span_t){.len = 0, .ptr = NULL};
    write_span_t span = {.len = 0, .ptr = &(q->data[q->head])};
    uint32_t to_end = q->capacity - q->head;
    span.len = to_end < circular_buffer_free(q) ? to_end : circular_buffer_free(q);

    return span;
};

void ring_commit_write(circular_buffer_t *q, uint32_t count) {
    if(!(q) || !(q->data)) return;
    if(count == 0) return;

    if(is_power_of_two(q->capacity)) {
        q->head = (q->head + count) & (q->capacity - 1);
    }
    else {
        q->head = (q->head + count) % q->capacity;
    };
}

read_span_t ring_claim_read(const circular_buffer_t *q) {
    if(!(q) || !(q->data)) return (read_span_t){.len = 0, .ptr = NULL};

    read_span_t span;
    span.ptr = &(q->data[q->tail]);

    uint32_t to_end = (q->tail > q->head) ? (q->capacity - q->tail) : (q->head - q->tail);
    span.len = to_end;

    return span;
};

void ring_release_read(circular_buffer_t *q, uint32_t count) {
    if(!(q) || !(q->data)) return;
    if((count == 0)) return;

    if(is_power_of_two(q->capacity)) {
        q->tail = (q->tail + count) & (q->capacity - 1);
    }
    else {
        q->tail = (q->tail + count) % q->capacity;
    }
}