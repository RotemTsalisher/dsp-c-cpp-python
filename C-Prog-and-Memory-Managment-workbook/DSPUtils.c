#include "DSPUtils.h"


/* Macro Functions (UnExposed) */
#define TWO_TO_THE_POWER(p)     (0x01 << (p))
#define BYTES_TO_BITS(bytes)    ((bytes) * 8)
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
};

const char* get_dsp_state_name(dsp_state_t state) {
    switch(state) {
        case DSP_STATE_INIT:
            return "Dsp State Init\n";
        case DSP_STATE_RUNNING:
            return "Dsp State Running\n";
        case DSP_STATE_PAUSED:
            return "Dsp State Paused\n";
        case DSP_STATE_ERROR:
            return "Dsp State Error\n";
        default:
            break;// corrupt state passed
    };

    return NULL;
};

void print_float_packet(float_packet_t* float_packet) {
    
    float packet_bits, packet_value, packet_bytes;

    memcpy(&packet_bits, &float_packet->raw_bits, sizeof(packet_bits));
    memcpy(&packet_value, &float_packet->value, sizeof(packet_value));
    memcpy(&packet_bytes, &float_packet->raw_bytes, sizeof(packet_bytes));

    printf("packet bits : %5.3f || packet value : %5.3f || packet bytes : %5.3f\n", packet_bits, packet_value, packet_bytes);
};

float* create_delay_line(uint32_t length_samples) {
    float *delay_line = (float*)calloc(length_samples, sizeof(float));
    if(!(delay_line)) return NULL;

    return delay_line;
};

void destroy_delay_line(float** delay_line_ptr) {
    if(!(delay_line_ptr) || !(*(delay_line_ptr))) return;

    free(*delay_line_ptr);
    *(delay_line_ptr) = NULL;
};

uint8_t is_system_little_endian(void) {
    
    uint16_t test_word = 0x0100;
    uint8_t *byte_ptr = (uint8_t*)&test_word;

    return ((*(byte_ptr)) == 0x00);
};

uint32_t swap_endian32(uint32_t val) {
    if(!(is_system_little_endian())) return val;

    uint32_t swapped = 0;
    swapped |= ((val & 0x000000FFu) << BYTES_TO_BITS(3));
    swapped |= ((val & 0x0000FF00u) << BYTES_TO_BITS(1));
    swapped |= ((val & 0x00FF0000u) >> BYTES_TO_BITS(1));
    swapped |= ((val & 0xFF000000u) >> BYTES_TO_BITS(3));

    return swapped;
};

float** allocate_track_matrix(uint32_t num_tracks, uint32_t num_samples) {

    if((num_samples == 0) || (num_tracks == 0)) return NULL;

    float** audio_matrix = (float**)malloc(sizeof(float*) * num_tracks);
    if(!(audio_matrix)) return NULL;

    for(int i = 0; i < num_tracks; ++i) {
        *(audio_matrix + i) = (float*)malloc(sizeof(float) * num_samples);
        if(!(*(audio_matrix + i))) {
            for(int j = 0; j < i; ++j) {
                free(*(audio_matrix + j));
            };
            free(audio_matrix);
            return NULL;
        };
    };

    return audio_matrix;
};

void mem_swap(void* a, void* b, uint32_t byte_size) {
    
    uint8_t byte_holder;

    for(int i = 0; i < byte_size; ++i) {
        memcpy((void*)&byte_holder, ((uint8_t*)a + i), 1);
        memcpy(((uint8_t*)a + i), ((uint8_t*)b + i), 1);
        memcpy(((uint8_t*)b + i), &byte_holder, 1); 
    };
};

uint8_t ring_buf_push(audio_ring_buf_t* buf, float sample) {
    
    if( !(buf) || (buf->capacity == 0) || !(buf->data)) return 1;
    if(buf->count == buf->capacity) {
        
        float *tmp = (float*)realloc(buf->data, 2 * buf->capacity * sizeof(float));
        if(!(tmp)) return 1;
        buf->data = tmp;
        buf->capacity *= 2;

    };

    buf->data[buf->count++] = sample;
    return 0;
};

void get_audio_param_data(audio_param_t* audio_param, void* data, uint32_t *length) {
    
    if(!(audio_param)) {
        *length = 0;
        return;
    };

    switch(audio_param->param_type) {
        case PARAM_INT:
            int* int_data = (int*)data;
            *int_data = audio_param->int_payload;
            break;
        case PARAM_FLOAT:
            float* float_data = (float*)data;
            *float_data = audio_param->float_payload;
            break;
        case PARAM_VECTOR:
            if(!(audio_param->vector_data) || (audio_param->vector_length == 0)) {
                *length = 0;
                return;
            }
            float** vector_data = (float**)data;
            *vector_data = audio_param->vector_data;
            *length = audio_param->vector_length;
            return;
    };

    *length = 1;
};

ref_buffer_t* ref_buf_retain(ref_buffer_t* buf) {
    if(!(buf)) return NULL;

    buf->ref_count++;
    return buf;
};

void ref_buf_release(ref_buffer_t* buf) {

    if(!(buf) || (buf->ref_count < 1)) {
        return ;
    };

    buf->ref_count--;
    if(buf->ref_count == 0) {
        if(buf->data != NULL) free(buf->data);
        free(buf);
    };

    return ;
};

void gc_sweep(gc_object_t** head_ref) {
    
    if(!(head_ref) || !(*head_ref)) return;

    gc_object_t **tmp = head_ref;
    gc_object_t *free_this = NULL;

    while(*tmp != NULL) {
        if((*tmp)->is_marked == 0) {
            free_this = *tmp;
            (*tmp) = (*tmp)->next;
            if(free_this->audio_buffer != NULL) free(free_this->audio_buffer);
            free(free_this);
            free_this = NULL;
        }
        else {
            (*tmp)->is_marked = 0;
            tmp = &((*tmp)->next);
        }
    };
};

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