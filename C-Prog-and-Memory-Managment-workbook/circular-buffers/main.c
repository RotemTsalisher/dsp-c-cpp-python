#include <stdio.h>
#include <stdlib.h>

#include "CircularBuffers.h"

static int matches_contents(circular_buffer_t* buffer,
                            const float* expected, uint32_t count) {
    if (circular_buffer_size(buffer) != count) {
        return 0;
    }

    for (uint32_t offset = 0; offset < count; ++offset) {
        float sample = 0.0f;
        ring_peek(buffer, offset, &sample);
        if (sample != expected[offset]) {
            return 0;
        }
    }
    return 1;
}

static int test_ring_write(void) {
    const float initial[] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float incoming[] = {5.0f, 6.0f, 7.0f, 8.0f};
    const float expected[] = {3.0f, 4.0f, 5.0f, 6.0f, 7.0f};
    circular_buffer_t* buffer = circular_buffer_init(6);
    float sample = 0.0f;
    int passed = 0;

    if (buffer == NULL) {
        fprintf(stderr, "Could not create ring_write test buffer.\n");
        return 0;
    }

    puts("\nTesting ring_write");
    if (ring_write(buffer, initial, 4) != 4 ||
        !matches_contents(buffer, initial, 4)) {
        fprintf(stderr, "Partial ring_write produced incorrect contents.\n");
        goto cleanup;
    }

    if (circular_buffer_pop(buffer, &sample) != 0 || sample != 1.0f ||
        circular_buffer_pop(buffer, &sample) != 0 || sample != 2.0f) {
        fprintf(stderr, "Could not advance the read index before wraparound.\n");
        goto cleanup;
    }

    if (ring_write(buffer, incoming, 4) != 3 ||
        !matches_contents(buffer, expected, 5) ||
        !circular_buffer_is_full(buffer)) {
        fprintf(stderr, "Clamped wrapped ring_write produced incorrect contents.\n");
        goto cleanup;
    }

    puts("ring_write partial, clamping, and wraparound tests passed.");
    passed = 1;

cleanup:
    free(buffer->data);
    free(buffer);
    return passed;
}

int main(void) {
    if (!test_ring_write()) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
