#include "DSPUtils.h"


/* Macro Functions (UnExposed) */
#define TWO_TO_THE_POWER(p)     (0x01 << (p))
#define ADC_NORMALIZE(p)        TWO_TO_THE_POWER((p) - 1)
#define SCALE_AFE_VALUE(channel_ptr, gain_factor, clip_limits) \
    do { \
        (*(channel_ptr)) *= (gain_factor); \
        if((*(channel_ptr)) > (clip_limits)) \
            (*(channel_ptr)) = (clip_limits); \
    } while(0);


/* static vars :*/

static float audio_buffer[1024];

/* */

float normalize_sample_16_bit(int16_t raw_adc) {

    float res = (float)raw_adc / ADC_NORMALIZE(16);
    return res;
};

void fir_init(const float* const coeffs, uint32_t num_taps, fir_filter_t* fir_filter) {
    fir_filter->coeffs = coeffs;
    fir_filter->num_of_taps = num_taps;
};

void biquad_init(const float* a, const float* b, biquad_filter_t* biquad) {
    
    biquad->a_[0] = 1;

    for(int i = 0; i < BIQUAD_COEFFS; ++i) {
        biquad->a_[i] = a[i];
        biquad->b_[i] = b[i];
        biquad->x_[i] = 0.0f;
        biquad->y_[i] = 0.0f;
    };
};

void biquad_reset(biquad_filter_t* biquad) {
    for(int i = 0; i < BIQUAD_COEFFS; ++i) {
        biquad->x_[i] = 0.0f;
        biquad->y_[i] = 0.0f;
    };
};

void update_afe_gains(afe_gain_config_t *cfg, float delta_db) {
    if(!(cfg)) return ;

    cfg->pre_gain_db += delta_db;
    cfg->post_gain_db += delta_db;
};

void inspect_process_memory_layout(void) {
    int stack_frame = 42;
    int *heap_frame = (int*)malloc(sizeof(int));

    printf("stack frame address : 0x%p || heap frame address : 0x%p || static global var address : 0x%x || code : 0x%p\n", (void*)&stack_frame, (void*)heap_frame, (void*)audio_buffer, (void*)inspect_process_memory_layout);
};

void deinterleave_pcm(const float* src, float* left_ch, float* right_ch, uint32_t num_frames) {
    
    if(!(src) || !(left_ch) || !(right_ch)) return;

    for(int i = 0; i < num_frames; ++i) {
        *(left_ch + i)      = *(src + 2 * i);
        *(right_ch + i) = *(src + 2 * i + 1); 
    };
};

uint32_t format_dsp_telemetry(char *dest_buf, uint32_t buf_capacity, uint32_t sample_rate, float snr_db) {

    if(!(dest_buf) || !(buf_capacity)) return 0;

    int written = snprintf(dest_buf, buf_capacity, "sr = %uHz || snr = %4.2fdB;\n", sample_rate, snr_db);

    if(written < 0) return 0;

    if(written >= buf_capacity) {
        return buf_capacity - 1;
    };
    return written;
}

#ifdef MODE_DEBUG
void print_fir_taps(fir_filter_t* fir_filter) {
    for(int i = 0; i < fir_filter->num_of_taps; ++i) {
        printf("coeffs[%d] = %5.3f || ", i, fir_filter->coeffs[i]);
    };
};

void print_biquad(biquad_filter_t* biquad) {
    for(int i = 0; i < BIQUAD_COEFFS; ++i) {
        printf("biquad->a[%d] = %4.2f\n", i, biquad->a_[i]);
        printf("biquad->b[%d] = %4.2f\n", i, biquad->b_[i]);
        printf("biquad->x[%d] = %4.2f\n", i, biquad->x_[i]);
        printf("biquad->y[%d] = %4.2f\n", i, biquad->y_[i]);
    }
};

void print_diff_in_size() {
    int size_audio_frame_header = sizeof(audio_frame_header_t);

    printf("audio frame header size: %d\n", size_audio_frame_header);
    printf("size diff is %d bytes\n", size_audio_frame_header - AUDIO_HEADER_SIZE);
};
#endif