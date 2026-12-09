#ifndef INC_DDS_H_
#define INC_DDS_H_




typedef enum
{
	SHAPE_SINE,
	SHAPE_SQUARE,
	SHAPE_SAWTOOTH,
	SHAPE_TRIANGLE,
	SHAPE_DAMPED_SINE
} waveform_shape_t;


typedef struct
{
	uint16_t duty_1000; // 0 ... 1000
} square_params_t;

typedef struct
{
	uint16_t rising; // 0 - falling; 1 - rising
} sawtooth_params_t;



typedef struct
{
	uint16_t symmetry_1000; // 0 ... 1000
} triangle_params_t;

typedef struct
{
	uint16_t decay;
} damped_sine_params_t;



typedef struct
{
	waveform_shape_t shape;
	uint16_t amp_12b;
	uint16_t offset_12b;
	float freq_hz;
	union
	{
		square_params_t square;
		triangle_params_t triangle;
		sawtooth_params_t sawtooth;
		damped_sine_params_t damped_sine;
	} extra;
} waveform_params_t;

void dds_init();
uint16_t dds_next_sample();
void dds_update_params(waveform_params_t* params);

#endif /* INC_DDS_H_ */
