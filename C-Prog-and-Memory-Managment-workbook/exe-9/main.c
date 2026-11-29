#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "../DSPUtils.h"

static int report_result(const char *name, int passed)
{
    printf("[%s] %s\n", passed ? "PASS" : "FAIL", name);
    return passed ? 0 : 1;
}

int main(void)
{
    int failures = 0;

    puts("Exercise 9.1: Dynamic audio buffer expansion");

    const float samples[] = {
        0.0f, -1.25f, 3.5f, -4.75f, 5.0f,
        6.25f, 7.5f, -8.0f, 9.25f
    };
    const size_t sample_count = sizeof samples / sizeof samples[0];
    audio_ring_buf_t buffer = {0};
    buffer.capacity = 2;
    buffer.data = malloc(buffer.capacity * sizeof *buffer.data);

    failures += report_result("initial buffer allocation succeeds",
                              buffer.data != NULL);

    if (buffer.data != NULL) {
        int first_pushes_succeeded = 1;
        for (size_t i = 0; i < 2; ++i) {
            if (ring_buf_push(&buffer, samples[i]) != 0) {
                first_pushes_succeeded = 0;
                break;
            }
        }
        failures += report_result("pushes fit before the initial capacity is full",
                                  first_pushes_succeeded &&
                                      buffer.count == 2 &&
                                      buffer.capacity == 2);

        int remaining_pushes_succeeded = first_pushes_succeeded;
        for (size_t i = 2; i < sample_count; ++i) {
            const int pushed = ring_buf_push(&buffer, samples[i]) == 0;
            printf("Push sample[%zu] = %.2f: %s, capacity=%u\n",
                   i, samples[i], pushed ? "success" : "failure",
                   (unsigned)buffer.capacity);
            if (!pushed) {
                remaining_pushes_succeeded = 0;
                break;
            }
        }

        printf("Final buffer: count=%u, capacity=%u\n",
               (unsigned)buffer.count, (unsigned)buffer.capacity);
        for (uint32_t i = 0; i < buffer.count; ++i) {
            printf("  data[%u] = %.2f\n",
                   (unsigned)i, buffer.data[i]);
        }

        int contents_preserved = buffer.count == sample_count;
        if (contents_preserved) {
            for (size_t i = 0; i < sample_count; ++i) {
                if (buffer.data[i] != samples[i]) {
                    contents_preserved = 0;
                    break;
                }
            }
        }
        failures += report_result(
            "multiple expansions preserve every sample in order",
            remaining_pushes_succeeded && buffer.capacity == 16 &&
                contents_preserved);

        free(buffer.data);
        buffer.data = NULL;
    }

    audio_ring_buf_t zero_capacity_buffer = {0};
    failures += report_result(
        "zero-capacity buffer is rejected",
        ring_buf_push(&zero_capacity_buffer, 1.0f) != 0);

    audio_ring_buf_t missing_data_buffer = {NULL, 2, 0};
    failures += report_result(
        "buffer with NULL data is rejected",
        ring_buf_push(&missing_data_buffer, 1.0f) != 0);

    failures += report_result("NULL buffer is rejected",
                              ring_buf_push(NULL, 1.0f) != 0);

    puts("\nExercise 9.2: Tagged audio parameter access");

    audio_param_t param = {0};
    uint32_t length = 0;
    const int int_values[] = {0, -42, INT_MIN, INT_MAX};
    int int_tests_passed = 1;

    param.param_type = PARAM_INT;
    for (size_t i = 0; i < sizeof int_values / sizeof int_values[0]; ++i) {
        int int_result = 0;
        param.int_payload = int_values[i];
        get_audio_param_data(&param, &int_result, &length);
        printf("Integer input=%d, output=%d, length=%u\n",
               int_values[i], int_result, (unsigned)length);
        if (int_result != int_values[i] || length != 1) {
            int_tests_passed = 0;
        }
    }
    failures += report_result("integer payloads include zero and limits",
                              int_tests_passed);

    const float float_values[] = {0.0f, -1.25f, 1000.5f};
    int float_tests_passed = 1;
    param.param_type = PARAM_FLOAT;
    for (size_t i = 0; i < sizeof float_values / sizeof float_values[0]; ++i) {
        float float_result = 0.0f;
        param.float_payload = float_values[i];
        get_audio_param_data(&param, &float_result, &length);
        printf("Float input=%.2f, output=%.2f, length=%u\n",
               float_values[i], float_result, (unsigned)length);
        if (float_result != float_values[i] || length != 1) {
            float_tests_passed = 0;
        }
    }
    failures += report_result("float payloads include zero and negatives",
                              float_tests_passed);

    float vector[] = {0.25f, -0.5f, 0.75f, 1.0f};
    float *vector_result = NULL;
    param.param_type = PARAM_VECTOR;
    param.vector_data = vector;
    param.vector_length = (uint32_t)(sizeof vector / sizeof vector[0]);
    get_audio_param_data(&param, &vector_result, &length);

    printf("Retrieved vector pointer: %p\n", (void *)vector_result);
    printf("Values read through retrieved pointer (length=%u):",
           (unsigned)length);
    int vector_values_match = vector_result == vector &&
                              length == param.vector_length;
    if (vector_values_match) {
        for (uint32_t i = 0; i < length; ++i) {
            printf(" %.2f", vector_result[i]);
            if (vector_result[i] != vector[i]) {
                vector_values_match = 0;
            }
        }
    } else {
        printf(" (not read: returned pointer or length did not match)");
    }
    putchar('\n');
    failures += report_result(
        "retrieved vector pointer, length, and contents are correct",
        vector_result == vector && vector_values_match);

    param.vector_data = NULL;
    param.vector_length = 4;
    vector_result = NULL;
    length = 99;
    get_audio_param_data(&param, &vector_result, &length);
    failures += report_result("NULL vector payload reports zero length",
                              length == 0);

    param.vector_data = vector;
    param.vector_length = 0;
    vector_result = NULL;
    length = 99;
    get_audio_param_data(&param, &vector_result, &length);
    failures += report_result("empty vector payload reports zero length",
                              length == 0);

    length = 99;
    get_audio_param_data(NULL, &vector_result, &length);
    failures += report_result("NULL parameter reports zero length",
                              length == 0);

    printf("\nResult: %s (%d failed tests)\n",
           failures == 0 ? "all executed tests passed" : "some tests failed",
           failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
