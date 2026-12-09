#ifndef INC_SH1106_H_
#define INC_SH1106_H_
#include "stm32f4xx_hal.h"

#define SH1106_DEFAULT_WIDTH   132
#define SH1106_DEFAULT_HEIGHT  64
#define SH1106_DEFAULT_ADDRESS ((0x3C << 1))
#define SH1106_DEFAULT_HI2C 	hi2c1

typedef enum
{
	SH1106_FLAG_LOCKED = (1 << 0),
	SH1106_FLAG_CLEAR = (1 << 1)
} OledStatusFlag;

typedef enum
{
	SH1106_COLOR_BLACK = 0,
	SH1106_COLOR_WHITE = 1
} OledColor_t;

typedef uint8_t OledStatus_t;

typedef struct
{
	uint8_t* buffer;
	I2C_HandleTypeDef* hi2c;
	uint8_t I2C_address;
	uint8_t width;
	uint8_t height;
	uint16_t buf_size;
	volatile OledStatus_t status;
	uint8_t _page_refresh_num;

} OledHandle_t;

void SH1106_set_default_handle(OledHandle_t* holed, uint8_t* buf);
void SH1106_init(OledHandle_t* holed);
void SH1106_refresh(OledHandle_t* holed);
void SH1106_set_pixel(OledHandle_t* holed, uint8_t x, uint8_t y, OledColor_t color);
OledColor_t SH1106_get_pixel(OledHandle_t* holed, uint8_t x, uint8_t y);
void SH1106_set_flag(OledHandle_t* holed, OledStatusFlag flag);
void SH1106_clear_flag(OledHandle_t* holed, OledStatusFlag flag);
uint8_t SH1106_get_flag(OledHandle_t* holed, OledStatusFlag flag);
void SH1106_DMA_TC_IT_handler(OledHandle_t* holed);

void SH1106_fill(OledHandle_t* holed, OledColor_t color);
void SH1106_write_char(OledHandle_t* holed, uint8_t x0, uint8_t y0, uint8_t ch, OledColor_t color);
uint8_t SH1106_write_string(OledHandle_t* holed, uint8_t x0, uint8_t y0, uint8_t* string, OledColor_t color);
void SH1106_toggle_bit(OledHandle_t* holed, uint8_t x, uint8_t y);
void SH1106_draw_line(OledHandle_t* holed, int16_t x0, int16_t x1, int16_t y0, int16_t y1, OledColor_t color);
void SH1106_fill_rect(OledHandle_t* holed, uint8_t x0, uint8_t x1, uint8_t y0, uint8_t y1, OledColor_t color);
void SH1106_toggle_rect(OledHandle_t* holed, uint8_t x0, uint8_t x1, uint8_t y0, uint8_t y1);

void SH1106_turn_on(OledHandle_t* holed);
void SH1106_turn_off(OledHandle_t* holed);

#endif /* INC_SH1106_H_ */
