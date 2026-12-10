#include <stdio.h>
#include <stdlib.h>

#include "CircularBuffers.h"

static int values_match(const float* actual, const float* expected,
                        uint32_t count) {
    for (uint32_t i = 0; i < count; ++i) {
        if (actual[i] != expected[i]) {
            return 0;
        }
    }
    return 1;
}

static int read_span_matches(read_span_t span, const float* expected,
                             uint32_t count) {
    if (span.len != count) {
        return 0;
    }

    return values_match(span.ptr, expected, count);
}

static void print_values(const float* values, uint32_t count) {
    printf("[");
    for (uint32_t i = 0; i < count; ++i) {
        printf("%s%.1f", i == 0 ? "" : ", ", values[i]);
    }
    printf("]");
}

static void print_ring_state(const char* label, circular_buffer_t* buffer) {
    printf("%s: head=%u tail=%u size=%u free=%u\n",
           label, buffer->head, buffer->tail,
           circular_buffer_size(buffer), circular_buffer_free(buffer));
}

static int test_claim_commit_release(uint32_t capacity) {
    const float initial_values[] = {
        1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f
    };
    float wrapped_values[3];
    const float final_value[] = {101.0f};
    float full_values[8];
    circular_buffer_t* buffer = circular_buffer_init(capacity);
    int passed = 0;

    if (buffer == NULL) {
        fprintf(stderr, "Could not create capacity-%u test buffer.\n", capacity);
        return 0;
    }

    printf("\n=== Claim/commit/release test (capacity %u) ===\n", capacity);
    print_ring_state("Initial ring", buffer);

    write_span_t write_span = ring_claim_write(buffer);
    if (write_span.ptr != buffer->data + buffer->head ||
        write_span.len != capacity - 1) {
        fprintf(stderr, "Initial write claim returned the wrong span.\n");
        goto cleanup;
    }
    printf("ring_claim_write -> data[%u], len=%u\n",
           (uint32_t)(write_span.ptr - buffer->data), write_span.len);

    uint32_t initial_count = capacity - 2;
    wrapped_values[0] = initial_values[initial_count - 1];
    wrapped_values[1] = 100.0f;
    wrapped_values[2] = 101.0f;
    for (uint32_t i = 0; i < initial_count; ++i) {
        write_span.ptr[i] = initial_values[i];
    }
    printf("Caller writes ");
    print_values(write_span.ptr, initial_count);
    printf(" directly into the claimed span.\n");
    ring_commit_write(buffer, initial_count);
    printf("ring_commit_write(%u)\n", initial_count);
    print_ring_state("After commit", buffer);

    read_span_t read_span = ring_claim_read(buffer);
    if (read_span.ptr != buffer->data + buffer->tail ||
        !read_span_matches(read_span, initial_values, initial_count)) {
        fprintf(stderr, "Initial read claim returned incorrect data or length.\n");
        goto cleanup;
    }
    printf("ring_claim_read -> data[%u], len=%u, values=",
           (uint32_t)(read_span.ptr - buffer->data), read_span.len);
    print_values(read_span.ptr, read_span.len);
    printf("\n");

    ring_release_read(buffer, initial_count - 1);
    printf("ring_release_read(%u)\n", initial_count - 1);
    print_ring_state("After partial release", buffer);
    if (circular_buffer_size(buffer) != 1) {
        fprintf(stderr, "Partial read release advanced the tail incorrectly.\n");
        goto cleanup;
    }

    write_span = ring_claim_write(buffer);
    if (write_span.ptr != buffer->data + buffer->head ||
        write_span.len != 2) {
        fprintf(stderr, "Wrapped write claim did not stop at the array end.\n");
        goto cleanup;
    }
    printf("ring_claim_write -> data[%u], len=%u (stops at array end)\n",
           (uint32_t)(write_span.ptr - buffer->data), write_span.len);
    write_span.ptr[0] = 100.0f;
    write_span.ptr[1] = 101.0f;
    printf("Caller writes ");
    print_values(write_span.ptr, write_span.len);
    printf(" directly into the claimed span.\n");
    ring_commit_write(buffer, write_span.len);
    printf("ring_commit_write(%u)\n", write_span.len);
    print_ring_state("After wrapped write commit", buffer);

    if (buffer->head != 0 || circular_buffer_size(buffer) != 3) {
        fprintf(stderr, "Write commit did not wrap the head correctly.\n");
        goto cleanup;
    }

    read_span = ring_claim_read(buffer);
    if (read_span.len != 3 ||
        !read_span_matches(read_span, wrapped_values, 3)) {
        fprintf(stderr, "Read claim across wrap returned incorrect data.\n");
        goto cleanup;
    }
    printf("ring_claim_read -> data[%u], len=%u, values=",
           (uint32_t)(read_span.ptr - buffer->data), read_span.len);
    print_values(read_span.ptr, read_span.len);
    printf("\n");

    ring_release_read(buffer, 2);
    printf("ring_release_read(2)\n");
    read_span = ring_claim_read(buffer);
    if (!read_span_matches(read_span, final_value, 1)) {
        fprintf(stderr, "Partial read release did not preserve the remaining item.\n");
        goto cleanup;
    }
    printf("Next read claim -> data[%u], len=%u, values=",
           (uint32_t)(read_span.ptr - buffer->data), read_span.len);
    print_values(read_span.ptr, read_span.len);
    printf("\n");

    ring_release_read(buffer, 1);
    printf("ring_release_read(1)\n");
    print_ring_state("After tail wraps to start", buffer);
    if (buffer->tail != 0 || !circular_buffer_is_empty(buffer)) {
        fprintf(stderr, "Read release did not wrap the tail to the start.\n");
        goto cleanup;
    }

    write_span = ring_claim_write(buffer);
    if (write_span.len != capacity - 1) {
        fprintf(stderr, "Empty ring did not expose all usable write space.\n");
        goto cleanup;
    }
    printf("ring_claim_write on empty ring -> data[%u], len=%u\n",
           (uint32_t)(write_span.ptr - buffer->data), write_span.len);
    for (uint32_t i = 0; i < capacity - 1; ++i) {
        full_values[i] = 200.0f + (float)i;
        write_span.ptr[i] = full_values[i];
    }
    printf("Caller fills the ring with ");
    print_values(write_span.ptr, capacity - 1);
    printf(".\n");
    ring_commit_write(buffer, capacity - 1);
    printf("ring_commit_write(%u)\n", capacity - 1);
    print_ring_state("After filling ring", buffer);

    write_span = ring_claim_write(buffer);
    if (write_span.len != 0 || !circular_buffer_is_full(buffer)) {
        fprintf(stderr, "Full ring should expose no writable elements.\n");
        goto cleanup;
    }
    printf("ring_claim_write on full ring -> len=%u\n", write_span.len);

    read_span = ring_claim_read(buffer);
    if (!read_span_matches(read_span, full_values, capacity - 1)) {
        fprintf(stderr, "Full read claim returned incorrect data or length.\n");
        goto cleanup;
    }
    printf("ring_claim_read -> data[%u], len=%u, values=",
           (uint32_t)(read_span.ptr - buffer->data), read_span.len);
    print_values(read_span.ptr, read_span.len);
    printf("\n");
    ring_release_read(buffer, capacity - 1);
    printf("ring_release_read(%u)\n", capacity - 1);

    read_span = ring_claim_read(buffer);
    if (read_span.len != 0 || !circular_buffer_is_empty(buffer)) {
        fprintf(stderr, "Read claim should be empty after releasing all data.\n");
        goto cleanup;
    }
    printf("Final ring_claim_read -> len=%u\n", read_span.len);
    print_ring_state("Final ring", buffer);

    printf("All four API functions passed for capacity %u.\n", capacity);
    passed = 1;

cleanup:
    free(buffer->data);
    free(buffer);
    return passed;
}

static int test_ring_read(void) {
    const float initial_values[] = {10.0f, 20.0f, 30.0f, 40.0f};
    const float partial_values[] = {10.0f, 20.0f};
    const float remaining_values[] = {30.0f, 40.0f};
    const float end_values[] = {50.0f, 60.0f};
    const float prefix_values[] = {70.0f, 80.0f, 90.0f, 100.0f};
    const float wrapped_values[] = {101.0f, 102.0f, 103.0f};
    float dst[8] = {0.0f};
    circular_buffer_t* buffer = circular_buffer_init(6);
    int passed = 0;

    if (buffer == NULL) {
        fprintf(stderr, "Could not create ring_read test buffer.\n");
        return 0;
    }

    puts("\n=== Bulk ring_read test (capacity 6) ===");
    print_ring_state("Initial ring", buffer);

    uint32_t read_count = ring_read(buffer, dst, 3);
    if (read_count != 0 || !circular_buffer_is_empty(buffer)) {
        fprintf(stderr, "Reading from an empty ring should return zero.\n");
        goto cleanup;
    }
    printf("ring_read(dst, 3) on empty ring -> %u elements\n", read_count);

    if (ring_write(buffer, initial_values, 4) != 4) {
        fprintf(stderr, "Could not seed ring_read partial-read test.\n");
        goto cleanup;
    }
    print_ring_state("After writing initial values", buffer);

    read_count = ring_read(buffer, dst, 0);
    if (read_count != 0 || circular_buffer_size(buffer) != 4) {
        fprintf(stderr, "A zero-count read should not consume data.\n");
        goto cleanup;
    }
    printf("ring_read(dst, 0) -> %u elements; data remains queued\n",
           read_count);

    read_count = ring_read(buffer, dst, 2);
    if (read_count != 2 || !values_match(dst, partial_values, read_count)) {
        fprintf(stderr, "Partial ring_read returned incorrect data.\n");
        goto cleanup;
    }
    printf("ring_read(dst, 2) -> %u elements ", read_count);
    print_values(dst, read_count);
    printf("\n");
    print_ring_state("After partial read", buffer);

    read_count = ring_read(buffer, dst, 5);
    if (read_count != 2 ||
        !values_match(dst, remaining_values, read_count)) {
        fprintf(stderr, "ring_read did not clamp to available data.\n");
        goto cleanup;
    }
    printf("ring_read(dst, 5) with 2 available -> %u elements ", read_count);
    print_values(dst, read_count);
    printf("\n");
    print_ring_state("After clamped read", buffer);

    if (ring_write(buffer, end_values, 2) != 2) {
        fprintf(stderr, "Could not seed exact-to-end ring_read test.\n");
        goto cleanup;
    }
    print_ring_state("Data positioned at array end", buffer);

    read_count = ring_read(buffer, dst, 2);
    if (read_count != 2 || !values_match(dst, end_values, read_count)) {
        fprintf(stderr, "Read ending exactly at the array boundary failed.\n");
        goto cleanup;
    }
    printf("ring_read(dst, 2) ending at array boundary -> %u elements ",
           read_count);
    print_values(dst, read_count);
    printf("\n");
    print_ring_state("After boundary read", buffer);

    if (ring_write(buffer, prefix_values, 4) != 4 ||
        ring_read(buffer, dst, 4) != 4 ||
        !values_match(dst, prefix_values, 4)) {
        fprintf(stderr, "Could not position cursors for wrapped read test.\n");
        goto cleanup;
    }
    print_ring_state("Empty ring positioned near array end", buffer);

    if (ring_write(buffer, wrapped_values, 3) != 3) {
        fprintf(stderr, "Could not seed wrapped ring_read test.\n");
        goto cleanup;
    }
    print_ring_state("After writing values across the end", buffer);

    read_count = ring_read(buffer, dst, 5);
    if (read_count != 3 ||
        !values_match(dst, wrapped_values, read_count)) {
        fprintf(stderr, "Wrapped ring_read returned incorrect data.\n");
        goto cleanup;
    }
    printf("ring_read(dst, 5) across wrap with 3 available -> %u elements ",
           read_count);
    print_values(dst, read_count);
    printf("\n");
    print_ring_state("After wrapped read", buffer);

    puts("All ring_read tests passed.");
    passed = 1;

cleanup:
    free(buffer->data);
    free(buffer);
    return passed;
}

int main(void) {
    if (!test_claim_commit_release(6) ||
        !test_claim_commit_release(8) ||
        !test_ring_read()) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
