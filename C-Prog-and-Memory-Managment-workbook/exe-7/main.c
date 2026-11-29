#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "../DSPUtils.h"

static int report_result(const char *test_name, int passed)
{
    printf("[%s] %s\n", passed ? "PASS" : "FAIL", test_name);
    return passed ? 0 : 1;
}

int main(void)
{
    int failures = 0;

    puts("Exercise 7.1: Dynamic delay line allocation and deallocation");
    const uint32_t delay_length = 8;
    float *delay_line = create_delay_line(delay_length);
    failures += report_result("delay line allocation succeeds",
                              delay_line != NULL);

    if (delay_line != NULL) {
        int zero_initialized = 1;
        for (uint32_t i = 0; i < delay_length; ++i) {
            if (delay_line[i] != 0.0f) {
                zero_initialized = 0;
                break;
            }
        }
        failures += report_result("all allocated samples start at zero",
                                  zero_initialized);

        delay_line[0] = 1.0f;
        delay_line[delay_length - 1] = -1.0f;
        destroy_delay_line(&delay_line);
        failures += report_result("destroy frees the line and sets pointer to NULL",
                                  delay_line == NULL);
    }

    float *null_line = NULL;
    destroy_delay_line(&null_line);
    destroy_delay_line(NULL);
    failures += report_result("destroy safely handles NULL inputs",
                              null_line == NULL);

    puts("\nExercise 7.2: Endianness detection and 32-bit byte swap");
    const uint16_t marker = 1;
    const uint8_t expected_little_endian =
        (*(const uint8_t *)&marker == 1u);
    const uint8_t detected_little_endian = is_system_little_endian();
    printf("Detected byte order: %s-endian\n",
           detected_little_endian ? "little" : "big");
    failures += report_result("runtime endianness detection",
                              detected_little_endian == expected_little_endian);

    const uint32_t inputs[] = {
        UINT32_C(0x12345678),
        UINT32_C(0x00FF0102),
        UINT32_C(0x00000000),
        UINT32_MAX
    };
    const uint32_t expected_swaps[] = {
        UINT32_C(0x78563412),
        UINT32_C(0x0201FF00),
        UINT32_C(0x00000000),
        UINT32_MAX
    };
    int swap_tests_passed = 1;

    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i) {
        const uint32_t expected = detected_little_endian
                                      ? expected_swaps[i]
                                      : inputs[i];
        const uint32_t actual = swap_endian32(inputs[i]);
        const int passed = actual == expected;
        printf("swap_endian32(0x%08" PRIX32 ") = 0x%08" PRIX32
               " (expected 0x%08" PRIX32 ") [%s]\n",
               inputs[i], actual, expected, passed ? "PASS" : "FAIL");
        if (!passed) {
            swap_tests_passed = 0;
        }
    }
    failures += report_result("32-bit byte swap test vectors",
                              swap_tests_passed);

    const uint32_t round_trip_input = UINT32_C(0xA1B2C3D4);
    const uint32_t round_trip =
        swap_endian32(swap_endian32(round_trip_input));
    failures += report_result("swapping twice restores the original value",
                              round_trip == round_trip_input);

    printf("\nResult: %s (%d failed test group%s)\n",
           failures == 0 ? "all tests passed" : "some tests failed",
           failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}