#include <stdint.h>
#include "dds.h"
#include <math.h>
#include "stm32f4xx.h"

#define DDS_SAMPLE_RATE 200000u
#define DDS_SHIFT 23u
#define DDS_SINE_LUT_LENGTH 512

#ifndef M_PI
	#define M_PI 3.14159f
#endif


struct dds_context_t
{
    waveform_shape_t shape;
    uint32_t phase_acc;
    uint32_t phase_inc;

    uint16_t amp_12b;
    uint16_t offset_12b;

    uint32_t duty_thresh_12b;


    uint32_t sym_12b;
    uint32_t slope_up_q16;
    uint32_t slope_down_q16;

    uint16_t saw_rising;

    uint16_t lut_sine[DDS_SINE_LUT_LENGTH];
};

struct dds_context_t s_dds;


static inline uint16_t scale_sample_12b(uint32_t raw_0_4095, uint16_t amp, uint16_t offset) {
    int32_t centered = (int32_t)raw_0_4095 - 2048;
    int32_t scaled   = ((centered * (int32_t)amp) >> 12) + (int32_t)offset;

    if (scaled < 0)    return 0U;
    if (scaled > 4095) return 4095U;
    return (uint16_t)scaled;
}


static void build_sine_lut(uint16_t amp, uint16_t offset)
{
    for (uint32_t i = 0; i < DDS_SINE_LUT_LENGTH; i++)
    {
        float phase = (2.0f * M_PI * i) / DDS_SINE_LUT_LENGTH;
        float s = sinf(phase);
        int32_t smp = (int32_t)(s * amp) + offset;
        if (smp > 4095) smp = 4095;
        if (smp < 0) smp = 0;
        s_dds.lut_sine[i] = (uint16_t) smp;
    }
}


void dds_init()
{
	s_dds.shape = SHAPE_SINE;
	s_dds.phase_acc = 0u;
	s_dds.phase_inc = 0u;
	s_dds.amp_12b = 4095u;
	s_dds.offset_12b = 2048u;
	s_dds.duty_thresh_12b = 2048u;
	s_dds.sym_12b = 2048u;
	s_dds.slope_up_q16 = (4095ul << 16) / 2048u;
	s_dds.slope_down_q16 = (4095ul << 16) / (4095u - 2048u);
	s_dds.saw_rising = 1;
	build_sine_lut(s_dds.amp_12b, s_dds.offset_12b);
}


uint16_t dds_next_sample()
{
	s_dds.phase_acc += s_dds.phase_inc;
	uint16_t top12b = s_dds.phase_acc >> 20;
	uint32_t raw;
	uint16_t idx;
	switch (s_dds.shape)
	{
		case SHAPE_SINE:
			idx = s_dds.phase_acc >> DDS_SHIFT;
			return s_dds.lut_sine[idx];
		case SHAPE_SQUARE:
			raw = (top12b < s_dds.duty_thresh_12b) ? 4095U : 0U;
			return scale_sample_12b(raw, s_dds.amp_12b, s_dds.offset_12b);
		case SHAPE_SAWTOOTH:
			raw = s_dds.saw_rising ? top12b : 4095u - top12b;
			return scale_sample_12b(raw, s_dds.amp_12b, s_dds.offset_12b);
		case SHAPE_TRIANGLE:

			if (top12b < s_dds.sym_12b)
			{
				raw = (top12b * s_dds.slope_up_q16) >> 16;
			}
			else
			{
				raw = ((4095U - top12b) * s_dds.slope_down_q16) >> 16;
			}
			if (raw > 4095U) raw = 4095U;
			return scale_sample_12b(raw, s_dds.amp_12b, s_dds.offset_12b);
		case SHAPE_DAMPED_SINE:
			idx = s_dds.phase_acc >> DDS_SHIFT;
			return s_dds.lut_sine[idx];
		default:
			return s_dds.offset_12b;
	}

}

void dds_update_params(waveform_params_t* params)
{
	if (params == NULL) return;

	// uniwersalne
	uint64_t inc = (uint64_t)(params->freq_hz * (float)(1ULL<<32)) / DDS_SAMPLE_RATE;
	if (inc > (1ULL<<32) - 1) inc = (1ULL<<32) - 1;

	// triangle
	uint16_t sym = params->extra.triangle.symmetry_1000;
	if (sym < 1u) sym = 1u;
	if (sym > 999u) sym = 999u;

	uint32_t sym_12b = ((uint32_t)sym * 4095u) / 1000U;
	if (sym_12b < 1u) sym_12b = 1u;
	if (sym_12b > 4094u) sym_12b = 4094u;

	uint32_t slope_up = (4095ul << 16) / sym_12b;
	uint32_t slope_down = (4095ul << 16) / (4095UL - sym_12b);

	// square
	uint16_t duty = params->extra.square.duty_1000;
	if (duty > 1000u) duty = 1000u;
	uint32_t duty_12b = ((uint32_t)duty * 4096u) / 1000u;


	__disable_irq();
	    s_dds.shape = params->shape;
	    s_dds.phase_inc = (uint32_t)inc;
	    s_dds.amp_12b = params->amp_12b;
	    s_dds.offset_12b = params->offset_12b;
	    s_dds.duty_thresh_12b = duty_12b;
	    s_dds.sym_12b = sym_12b;
	    s_dds.slope_up_q16 = slope_up;
	    s_dds.slope_down_q16 = slope_down;
	    s_dds.saw_rising = params->extra.sawtooth.rising;

	    if (params->shape == SHAPE_SINE)
	    {
	        build_sine_lut(params->amp_12b, params->offset_12b);
		}
	    __enable_irq();
}
