#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../DSPUtils.h"

_Static_assert(sizeof(float) == sizeof(uint32_t),
               "This test requires 32-bit float");

static void print_packet(const char *label, float_packet_t *packet)
{
    printf("%s\n", label);
    printf("  stored value:   %.6f\n", packet->value);
    printf("  stored raw_bits: 0x%08" PRIX32 "\n", packet->raw_bits);
    printf("  stored raw_bytes: %02X %02X %02X %02X\n",
           (unsigned)packet->raw_bytes[0],
           (unsigned)packet->raw_bytes[1],
           (unsigned)packet->raw_bytes[2],
           (unsigned)packet->raw_bytes[3]);
    printf("  DSPUtils print_float_packet(): ");
    print_float_packet(packet);
}

int main(void)
{
    const float sample = -12.375f;
    float_packet_t seed;
    seed.value = sample;

    float_packet_t stored_as_value;
    stored_as_value.value = sample;

    float_packet_t stored_as_bits;
    stored_as_bits.raw_bits = seed.raw_bits;

    float_packet_t stored_as_bytes;
    memcpy(stored_as_bytes.raw_bytes, seed.raw_bytes,
           sizeof(stored_as_bytes.raw_bytes));

    puts("Exercise 6.1: DSP state names");
    for (dsp_state_t state = DSP_STATE_INIT;
         state <= DSP_STATE_ERROR;
         state = (dsp_state_t)(state + 1))
    {
        const char *name = get_dsp_state_name(state);
        printf("State %d: %s", (int)state, name ? name : "(unknown)\n");
    }

    const char *unknown_name = get_dsp_state_name((dsp_state_t)99);
    printf("Invalid state: %s\n",
           unknown_name ? unknown_name : "(unknown)");

    puts("\nExercise 6.2: Same float stored through three union views");
    print_packet("Initialized through .value:", &stored_as_value);
    print_packet("Initialized through .raw_bits:", &stored_as_bits);
    print_packet("Initialized through .raw_bytes:", &stored_as_bytes);

    printf("\nSign bit: %u\n",
           (unsigned)((stored_as_value.raw_bits >> 31) & 1u));

    return 0;
}