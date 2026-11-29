#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../DSPUtils.h"

static int report_result(const char *test_name, int passed)
{
    printf("[%s] %s\n", passed ? "PASS" : "FAIL", test_name);
    return passed ? 0 : 1;
}

static void print_bytes(const char *label, const unsigned char *bytes,
                        size_t byte_count)
{
    printf("%s", label);
    for (size_t i = 0; i < byte_count; ++i) {
        printf(" %02X", (unsigned)bytes[i]);
    }
    putchar('\n');
}

int main(void)
{
    int failures = 0;

    puts("Exercise 8.1: Multi-track audio buffer matrix allocation");
    const uint32_t num_tracks = 3;
    const uint32_t num_samples = 4;
    float **tracks = allocate_track_matrix(num_tracks, num_samples);
    failures += report_result("allocates the track pointer array and each track",
                              tracks != NULL);

    if (tracks != NULL) {
        int rows_are_distinct = 1;
        int samples_are_correct = 1;

        for (uint32_t track = 0; track < num_tracks; ++track) {
            for (uint32_t other = track + 1; other < num_tracks; ++other) {
                if (tracks[track] == tracks[other]) {
                    rows_are_distinct = 0;
                }
            }

            for (uint32_t sample = 0; sample < num_samples; ++sample) {
                tracks[track][sample] =
                    (float)(track * 10u + sample) + 0.5f;
            }
        }

        failures += report_result("each track has its own sample buffer",
                                  rows_are_distinct);

        puts("Written sample values:");
        for (uint32_t track = 0; track < num_tracks; ++track) {
            printf("  track %u:", (unsigned)track);
            for (uint32_t sample = 0; sample < num_samples; ++sample) {
                const float expected =
                    (float)(track * 10u + sample) + 0.5f;
                printf(" %.1f", tracks[track][sample]);
                if (tracks[track][sample] != expected) {
                    samples_are_correct = 0;
                }
            }
            putchar('\n');
        }
        failures += report_result("samples can be written and read per track",
                                  samples_are_correct);

        for (uint32_t track = 0; track < num_tracks; ++track) {
            free(tracks[track]);
        }
        free(tracks);
        puts("Freed each track buffer and then the pointer array.");
    }

    failures += report_result("zero tracks are rejected",
                              allocate_track_matrix(0, num_samples) == NULL);
    failures += report_result("zero samples are rejected",
                              allocate_track_matrix(num_tracks, 0) == NULL);
    puts("Note: a real mid-allocation malloc failure is not forced by this test.");

    puts("\nExercise 8.2: Generic full and partial byte swapping");
    unsigned char left[6] = {
        0x10, 0x20, 0x30, 0x40, 0x50, 0x60
    };
    unsigned char right[6] = {
        0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0
    };
    const unsigned char left_after_full_swap[6] = {
        0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0
    };
    const unsigned char right_after_full_swap[6] = {
        0x10, 0x20, 0x30, 0x40, 0x50, 0x60
    };

    print_bytes("Before full swap, A:", left, sizeof left);
    print_bytes("Before full swap, B:", right, sizeof right);
    mem_swap(left, right, (uint32_t)sizeof left);
    print_bytes("After full swap,  A:", left, sizeof left);
    print_bytes("After full swap,  B:", right, sizeof right);
    failures += report_result(
        "swaps all bytes in both buffers",
        memcmp(left, left_after_full_swap, sizeof left) == 0 &&
            memcmp(right, right_after_full_swap, sizeof right) == 0);

    unsigned char partial_left[6] = {
        0x10, 0x20, 0x30, 0x40, 0x50, 0x60
    };
    unsigned char partial_right[6] = {
        0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0
    };
    const unsigned char partial_left_expected[6] = {
        0xA0, 0xB0, 0xC0, 0x40, 0x50, 0x60
    };
    const unsigned char partial_right_expected[6] = {
        0x10, 0x20, 0x30, 0xD0, 0xE0, 0xF0
    };

    print_bytes("Before 3-byte partial swap, A:", partial_left,
                sizeof partial_left);
    print_bytes("Before 3-byte partial swap, B:", partial_right,
                sizeof partial_right);
    mem_swap(partial_left, partial_right, 3);
    print_bytes("After 3-byte partial swap,  A:", partial_left,
                sizeof partial_left);
    print_bytes("After 3-byte partial swap,  B:", partial_right,
                sizeof partial_right);
    failures += report_result(
        "swaps only the first 3 bytes and preserves both suffixes",
        memcmp(partial_left, partial_left_expected,
               sizeof partial_left) == 0 &&
            memcmp(partial_right, partial_right_expected,
                   sizeof partial_right) == 0);

    unsigned char unchanged_a[3] = {0x01, 0x02, 0x03};
    unsigned char unchanged_b[3] = {0xA1, 0xA2, 0xA3};
    const unsigned char original_a[3] = {0x01, 0x02, 0x03};
    const unsigned char original_b[3] = {0xA1, 0xA2, 0xA3};
    mem_swap(unchanged_a, unchanged_b, 0);
    failures += report_result(
        "zero-byte swap leaves both buffers unchanged",
        memcmp(unchanged_a, original_a, sizeof unchanged_a) == 0 &&
            memcmp(unchanged_b, original_b, sizeof unchanged_b) == 0);

    struct AudioPacket {
        uint32_t frame_id;
        float level;
        unsigned char channel;
    };
    struct AudioPacket packet_a = {100u, 0.5f, 'L'};
    struct AudioPacket packet_b = {200u, 1.5f, 'R'};
    mem_swap(&packet_a, &packet_b, (uint32_t)sizeof packet_a);
    printf("After whole-struct swap: A={frame=%" PRIu32 ", level=%.1f, channel=%c}, "
           "B={frame=%" PRIu32 ", level=%.1f, channel=%c}\n",
           packet_a.frame_id, packet_a.level, packet_a.channel,
           packet_b.frame_id, packet_b.level, packet_b.channel);
    failures += report_result(
        "swaps a complete struct without depending on its member types",
        packet_a.frame_id == 200u && packet_a.level == 1.5f &&
            packet_a.channel == 'R' && packet_b.frame_id == 100u &&
            packet_b.level == 0.5f && packet_b.channel == 'L');

    printf("\nResult: %s (%d failed test%s)\n",
           failures == 0 ? "all executed tests passed" : "some tests failed",
           failures, failures == 1 ? "" : "s");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}