#include <stdio.h>

#include "../DSPUtils.h"

int main(void)
{
    afe_gain_config_t gains = {
        .pre_gain_db = -2.5f,
        .post_gain_db = 1.5f
    };

    printf("Exercise 4.1: gain mutation\n");
    printf("Before: pre=%.2f dB, post=%.2f dB\n",
           gains.pre_gain_db,
           gains.post_gain_db);

    update_afe_gains(&gains, 3.25f);

    printf("After positive delta: pre=%.2f dB, post=%.2f dB\n",
           gains.pre_gain_db,
           gains.post_gain_db);

    update_afe_gains(&gains, -1.25f);

    printf("After negative delta: pre=%.2f dB, post=%.2f dB\n",
           gains.pre_gain_db,
           gains.post_gain_db);

    update_afe_gains(NULL, 10.0f);
    printf("NULL pointer update: no crash\n");

    printf("\nExercise 4.2: process memory layout\n");
    inspect_process_memory_layout();

    return 0;
}
