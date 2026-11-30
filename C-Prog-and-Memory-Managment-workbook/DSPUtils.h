#ifndef __DSPUTILS__H
#define __DSPUTILS__H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>

#define MODE_DEBUG

/* Macro Constants */
#define BIQUAD_COEFFS           3
#define BIQUAD_ORDER            (BIQUAD_COEFFS - 1)
#define AUDIO_HEADER_SIZE       (1 + 8 + 2 + 1 + 4) //in bytes

/* forward declerations */
typedef enum   ParamType              param_type_t;
typedef struct AudioParam             audio_param_t;
/* */
struct FirFilter {
    const float *coeffs;
    uint32_t num_of_taps;
};

struct BiQuad {         
    float a_[BIQUAD_COEFFS], b_[BIQUAD_COEFFS];
    float x_[BIQUAD_COEFFS], y_[BIQUAD_COEFFS];
};

struct AudioFrameHeader {
    uint8_t sync_byte;
    uint64_t timestamp_ns;
    uint16_t sample_rate;
    uint8_t channel_count;
    uint32_t frame_index;
};

struct AfeGainConfig {
    float pre_gain_db, post_gain_db;
};

enum DspState {
    DSP_STATE_INIT,
    DSP_STATE_RUNNING,
    DSP_STATE_PAUSED,
    DSP_STATE_ERROR
};

union FloatPacket {
    float value;
    uint8_t raw_bytes[4];
    uint32_t raw_bits;
};

struct AudioRingBuf {
    float *data;
    uint32_t capacity;
    uint32_t count;
};


enum ParamType {
    PARAM_INT,
    PARAM_FLOAT,
    PARAM_VECTOR
};

struct AudioParam {

    param_type_t param_type;
    union payload {
        int int_payload;
        float float_payload;
        struct vector_payload {
            float* vector_data;
            uint32_t vector_length;
        };
    };  
};

struct RefBuffer {
    float *data;
    uint32_t ref_count;
    uint32_t size;
};

struct GcObject {
    
    float *audio_buffer;
    struct GcObject *next;
    uint8_t is_marked;
};

#ifdef MODE_DEBUG
struct UnoptimizedBufferMeta {
    uint8_t valid;
    double max_amplitude;
    uint16_t num_channls;
    float peak_frequency;
    uint8_t muted;
    uint64_t frame_id;
};

struct OptimizedBufferMeta {
    double max_amplitude;
    uint64_t frame_id;

    uint16_t num_channls;
    float peak_frequency;
    uint8_t valid;
    uint8_t muted;
};

#endif

typedef struct FirFilter              fir_filter_t;
typedef struct BiQuad                 biquad_filter_t;
typedef struct AudioFrameHeader       audio_frame_header_t; 
typedef struct UnoptimizedBufferMeta  unoptimized_buffer_meta_t;
typedef struct OptimizedBufferMeta    optimized_buffer_meta_t;
typedef struct AfeGainConfig          afe_gain_config_t;
typedef enum   DspState               dsp_state_t;
typedef union  FloatPacket            float_packet_t;
typedef struct AudioRingBuf           audio_ring_buf_t;
typedef enum   ParamType              param_type_t;
typedef struct AudioParam             audio_param_t;
typedef struct RefBuffer              ref_buffer_t;
typedef struct GcObject               gc_object_t;

float normalize_sample_16_bit(int16_t raw_adc);
void fir_init(const float* const coeffs, uint32_t num_taps, fir_filter_t* fir_filter);
void biquad_init(const float* a, const float* b, biquad_filter_t* biquad);
void biquad_reset(biquad_filter_t* biquad);
void update_afe_gains(afe_gain_config_t *cfg, float delta_db);
void inspect_process_memory_layout(void);
void deinterleave_pcm(const float* src, float* left_ch, float* right_ch, uint32_t num_frames);
uint32_t format_dsp_telemetry(char *dest_buf, uint32_t buf_capacity, uint32_t sample_rate, float snr_db);
const char* get_dsp_state_name(dsp_state_t state);
void print_float_packet(float_packet_t* float_packet);
float* create_delay_line(uint32_t length_samples);
void destroy_delay_line(float** delay_line_ptr);
uint32_t swap_endian32(uint32_t val);
uint8_t is_system_little_endian(void);
float** allocate_track_matrix(uint32_t num_tracks, uint32_t num_samples);
void mem_swap(void* a, void* b, uint32_t byte_size);
uint8_t ring_buf_push(audio_ring_buf_t* buf, float sample);
void get_audio_param_data(audio_param_t* audio_param, void* data, uint32_t *length);

ref_buffer_t* ref_buf_retain(ref_buffer_t* buf);
void ref_buf_release(ref_buffer_t* buf);
void gc_sweep(gc_object_t** head_ref);

#ifdef MODE_DEBUG
void print_fir_taps(fir_filter_t* fir_filter);
void print_biquad(biquad_filter_t* biquad);
void print_diff_in_size();
#endif

#endif