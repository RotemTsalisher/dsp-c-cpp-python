#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "CircularBuffers.h"

static void print_buffer(const char* label, const circular_buffer_t* buffer) {
    uint32_t index = buffer->tail;

    printf("%s: [", label);
    while (index != buffer->head) {
        printf("%.0f", buffer->data[index]);
        index = (index + 1U) % buffer->capacity;
        if (index != buffer->head) {
            printf(", ");
        }
    }
    puts("]");
}

static int test_capacity(uint32_t capacity, const char* path) {
    circular_buffer_t* buffer = circular_buffer_init(capacity);
    uint32_t usable;
    int passed = 0;

    if (buffer == NULL) {
        fprintf(stderr, "Could not create capacity-%" PRIu32 " buffer.\n",
                capacity);
        return 0;
    }

    usable = capacity - 1U;
    printf("\nTesting %s (physical capacity=%" PRIu32
           ", usable slots=%" PRIu32 ")\n",
           path, capacity, usable);

    for (uint32_t value = 1; value <= usable; ++value) {
        if (circular_buffer_push(buffer, (float)value) != 0) {
            fprintf(stderr, "Push failed before the buffer became full.\n");
            goto cleanup;
        }
    }
    print_buffer("Filled", buffer);
    if (!circular_buffer_is_full(buffer) ||
        circular_buffer_size(buffer) != usable ||
        circular_buffer_free(buffer) != 0) {
        fprintf(stderr, "Full-buffer state was incorrect.\n");
        goto cleanup;
    }

    for (uint32_t value = usable + 1U; value <= usable + 2U; ++value) {
        if (circular_buffer_push(buffer, (float)value) != 0) {
            fprintf(stderr, "Overwrite-oldest push failed.\n");
            goto cleanup;
        }
        printf("Pushed %" PRIu32 " into full buffer: ", value);
        print_buffer("contents", buffer);
    }
    if (!circular_buffer_is_full(buffer) ||
        circular_buffer_size(buffer) != usable ||
        circular_buffer_free(buffer) != 0) {
        fprintf(stderr, "Overwrite changed the full-buffer state incorrectly.\n");
        goto cleanup;
    }

    for (uint32_t expected = 3; expected <= usable + 2U; ++expected) {
        float sample = 0.0f;
        if (circular_buffer_pop(buffer, &sample) != 0 ||
            sample != (float)expected) {
            fprintf(stderr, "FIFO mismatch: expected %" PRIu32
                    ", got %.0f.\n", expected, sample);
            goto cleanup;
        }
        printf("Popped %.0f\n", sample);
    }

    if (!circular_buffer_is_empty(buffer) ||
        circular_buffer_size(buffer) != 0 ||
        circular_buffer_free(buffer) != usable) {
        fprintf(stderr, "Buffer did not return to its empty state.\n");
        goto cleanup;
    }

    printf("%s passed.\n", path);
    passed = 1;

cleanup:
    free(buffer->data);
    free(buffer);
    return passed;
}

int main(void) {
    if (!test_capacity(4, "power-of-two fast path")) {
        return EXIT_FAILURE;
    }
    if (!test_capacity(5, "non-power-of-two fallback")) {
        return EXIT_FAILURE;
    }

    puts("\nIndexing tests passed.");
    return EXIT_SUCCESS;
}
