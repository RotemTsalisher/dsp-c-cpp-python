#include <stdint.h>
#include <stdio.h>

#include "../DSPUtils.h"

int main(void)
{
    const float interleaved[] = {
        1.0f, -1.0f,
        2.0f, -2.0f,
        3.0f, -3.0f
    };
    float left[3] = {0};
    float right[3] = {0};

    puts("Exercise 5.1: Interleaved PCM deinterleaving");
    deinterleave_pcm(interleaved, left, right, 3);

    for (uint32_t i = 0; i < 3; ++i)
    {
        printf("Frame %u: left=%.1f, right=%.1f\n",
               i,
               left[i],
               right[i]);
    }

    puts("\nExercise 5.2: DSP telemetry formatting");

    char telemetry[64];
    uint32_t written =
        format_dsp_telemetry(telemetry, sizeof(telemetry), 48000, 87.35f);

    printf("Written characters: %u\n", written);
    printf("Telemetry: %s", telemetry);

    char small_buffer[16];
    uint32_t truncated =
        format_dsp_telemetry(small_buffer, sizeof(small_buffer), 48000, 87.35f);

    printf("Small buffer written: %u\n", truncated);
    printf("Small buffer: %s\n", small_buffer);

    char zero_buffer[1];
    printf("NULL buffer result: %u\n",
           format_dsp_telemetry(NULL, 32, 48000, 87.35f));
    printf("Zero capacity result: %u\n",
           format_dsp_telemetry(zero_buffer, 0, 48000, 87.35f));

    return 0;
}