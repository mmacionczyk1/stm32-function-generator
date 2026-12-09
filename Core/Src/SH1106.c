#include "SH1106.h"
#include <string.h>
#include "fonts.h"
#include "main.h"

#define SH1106_OFFSET_X 2
#define SH1106_OFFSET_Y 0
#define ABS(x) (x > 0 ? x : -x)

static void SH1106_send_cmd(OledHandle_t* holed, uint8_t cmd);
static void SH1106_refresh_page(OledHandle_t* holed, uint8_t page);


static void SH1106_send_cmd(OledHandle_t* holed, uint8_t cmd)
{
	static uint8_t data[2] = {0x00, 0x00};
	data[1] = cmd;
	HAL_I2C_Master_Transmit(holed->hi2c, holed->I2C_address, data, 2, 100);
}

void SH1106_set_default_handle(OledHandle_t* holed, uint8_t* buf)
{
	holed->buffer = buf;
	holed->hi2c = &SH1106_DEFAULT_HI2C;
	holed->I2C_address = SH1106_DEFAULT_ADDRESS;
	holed->width = SH1106_DEFAULT_WIDTH;
	holed->height = SH1106_DEFAULT_HEIGHT;
	holed->buf_size = SH1106_DEFAULT_WIDTH * SH1106_DEFAULT_HEIGHT/8;
	holed->status = 0x00;
	holed->_page_refresh_num = 0;
}

void SH1106_init(OledHandle_t* holed)
{

	SH1106_send_cmd(holed, 0xAE); //display off
	//SH1106_send_cmd(holed, 0xB0|0x00); //Set Page Start Address for Page Addressing Mode,0-7
	SH1106_send_cmd(holed, 0x81); //--set contrast control register
	SH1106_send_cmd(holed, 0x50); // contrast value
	SH1106_send_cmd(holed, 0xA1); //--set segment re-map 0 to 127
	SH1106_send_cmd(holed, 0xA6); //--set normal display
	SH1106_send_cmd(holed, 0xA8); //--set multiplex ratio(1 to 64)
	SH1106_send_cmd(holed, 0x3F); // multiplex value
	SH1106_send_cmd(holed, 0xAD); // Set Pump Mode
	SH1106_send_cmd(holed, 0x8B); // Pump ON
	SH1106_send_cmd(holed, 0x30|0x01); // Set Pump Voltage 7.4
	SH1106_send_cmd(holed, 0xC8); //Set COM Output Scan Direction
	SH1106_send_cmd(holed, 0xD3); //-set display offset
	//SH1106_send_cmd(holed, 0x00); //-not offset
	SH1106_send_cmd(holed, 0x00);// | (2 & 0x0F));
	//SH1106_send_cmd(holed, 0x10);// | ((2 >> 4) & 0x0F));
	SH1106_send_cmd(holed, 0xD5); //--set display clock divide ratio/oscillator frequency
	SH1106_send_cmd(holed, 0xA0); //--set divide ratio
	SH1106_send_cmd(holed, 0xD9); //--set pre-charge period
	SH1106_send_cmd(holed, 0x1F); //
	SH1106_send_cmd(holed, 0xDA); //--set com pins hardware configuration
	SH1106_send_cmd(holed, 0x12);
	SH1106_send_cmd(holed, 0xDB); //--set vcomh
	SH1106_send_cmd(holed, 0x20); //
	SH1106_send_cmd(holed, 0xAF); //--turn on SH1106 panel
}

void SH1106_set_pixel(OledHandle_t* holed, uint8_t x, uint8_t y, OledColor_t color)
{
	x = (x + SH1106_OFFSET_X)%holed->width;
	y = (y + SH1106_OFFSET_Y)%holed->height;
	uint8_t page = y / 8;
	uint8_t bit_in_byte = y % 8;
	uint16_t index = x + page * holed->width;

	if(color)
	    holed->buffer[index] |= (1 << bit_in_byte);
	else
	    holed->buffer[index] &= ~(1 << bit_in_byte);

	SH1106_clear_flag(holed, SH1106_FLAG_CLEAR);
}

OledColor_t SH1106_get_pixel(OledHandle_t* holed, uint8_t x, uint8_t y)
{
	x = (x + SH1106_OFFSET_X)%holed->width;
	y = (y + SH1106_OFFSET_Y)%holed->height;
	uint8_t page = y / 8;
	uint8_t bit_in_byte = y % 8;
	uint16_t index = x + page * holed->width;
	return holed->buffer[index] & (1 << bit_in_byte);
}

static inline uint8_t is_refreshable(OledHandle_t* holed)
{
    return (!(holed->status & SH1106_FLAG_CLEAR)) && !(holed->status & SH1106_FLAG_LOCKED);
}

void SH1106_refresh(OledHandle_t* holed)
{
	if(!is_refreshable(holed))
	{
		return;
	}

	holed->_page_refresh_num = 0;
	SH1106_set_flag(holed, SH1106_FLAG_LOCKED);
	SH1106_refresh_page(holed, holed->_page_refresh_num);
}

static void SH1106_refresh_page(OledHandle_t* holed, uint8_t page)
{
	SH1106_send_cmd(holed, 0xB0 | page);
	SH1106_send_cmd(holed, 0x00);
	SH1106_send_cmd(holed, 0x10);
	while (HAL_I2C_GetState(holed->hi2c) != HAL_I2C_STATE_READY) {}
	HAL_I2C_Mem_Write_DMA(holed->hi2c, holed->I2C_address, 0x40, 1, &(holed->buffer[holed->width * page]), holed->width);
}

void SH1106_set_flag(OledHandle_t* holed, OledStatusFlag flag)
{
	holed->status |= flag;
}

void SH1106_clear_flag(OledHandle_t* holed, OledStatusFlag flag)
{
	holed->status &= ~flag;
}

uint8_t SH1106_get_flag(OledHandle_t* holed, OledStatusFlag flag)
{
	return (holed->status & flag);
}

void SH1106_DMA_TC_IT_handler(OledHandle_t* holed)
{
	holed->_page_refresh_num++;
	if (holed->_page_refresh_num < 8)
	{
		SH1106_refresh_page(holed, holed->_page_refresh_num);
	}
	else
	{
		holed->_page_refresh_num = 0;
		SH1106_clear_flag(holed, SH1106_FLAG_LOCKED);
		SH1106_set_flag(holed, SH1106_FLAG_CLEAR);
	}
}

void SH1106_fill(OledHandle_t* holed, OledColor_t color)
{
	uint8_t c = 0;
	switch (color)
	{
		case SH1106_COLOR_WHITE:
			c = 0xFF;
			break;
		case SH1106_COLOR_BLACK:
			c = 0x00;
			break;
		default:
			return;
	}
	memset(holed->buffer, c, holed->buf_size);
	SH1106_clear_flag(holed, SH1106_FLAG_CLEAR);
}

void SH1106_write_char(OledHandle_t* holed, uint8_t x0, uint8_t y0, uint8_t ch, OledColor_t color)
{
	const FontBmp* bmp = get_char_bmp(ch);
	if (!bmp)
		return;

	uint8_t width = bmp->width;
	uint8_t height = bmp->height;
	const uint8_t *data = bmp->data;

	for (uint8_t x = 0; x < width; x++)
	{
		uint8_t byte = data[x];
		for (uint8_t y = 0; y < height; y++)
		{
			OledColor_t c = (color ^ ((byte >> y) & 0x01)) ? SH1106_COLOR_BLACK : SH1106_COLOR_WHITE;
			SH1106_set_pixel(holed, (x0 + x), y0 + y, c);
		}
	}

}

uint8_t SH1106_write_string(OledHandle_t* holed, uint8_t x0, uint8_t y0, uint8_t* string, OledColor_t color)
{
	uint8_t x00 = x0;
	while (*string)
	{
		const FontBmp* bmp = get_char_bmp(*string);
		if (!bmp)
			continue;

		if (x0 + bmp->width + 2> holed->width)
			break;

		SH1106_write_char(holed, x0, y0, *string++, color);
		x0 += bmp->width + 1;
	}
	return x0 - x00;
}

void SH1106_toggle_bit(OledHandle_t* holed, uint8_t x, uint8_t y)
{
	OledColor_t current = SH1106_get_pixel(holed, x, y);
	SH1106_set_pixel(holed, x, y, !current);
}

void SH1106_draw_line(OledHandle_t* holed,
                      int16_t x0, int16_t y0,
                      int16_t x1, int16_t y1,
                      OledColor_t color)
{
    int16_t dx = ABS(x1 - x0);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t dy = -ABS(y1 - y0);
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx + dy;
    int16_t e2;

    while (1)
    {
        if (x0 >= 0 && x0 < holed->width && y0 >= 0 && y0 < holed->height)
        {
            uint16_t idx = x0 + (y0 / 8) * holed->width;
            uint8_t bit = 1 << (y0 % 8);

            if (color == SH1106_COLOR_WHITE)
                holed->buffer[idx] |= bit;
            else
                holed->buffer[idx] &= ~bit;
        }

        if (x0 == x1 && y0 == y1)
            break;

        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }

    SH1106_clear_flag(holed, SH1106_FLAG_CLEAR);
}


void SH1106_fill_rect(OledHandle_t* holed, uint8_t x0, uint8_t x1, uint8_t y0, uint8_t y1, OledColor_t color)
{
    if (x0 > x1) { uint8_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { uint8_t t = y0; y0 = y1; y1 = t; }

    for (uint8_t y = y0; y <= y1; y++)
    {
        uint8_t yo = (y + SH1106_OFFSET_Y) % holed->height;

        for (uint8_t x = x0; x <= x1; x++)
        {
            uint8_t xo = (x + SH1106_OFFSET_X) % holed->width;
            uint16_t idx = xo + (yo / 8) * holed->width;

            if (color == SH1106_COLOR_WHITE)
                holed->buffer[idx] |= (1 << (yo % 8));
            else
                holed->buffer[idx] &= ~(1 << (yo % 8));
        }
    }
    SH1106_clear_flag(holed, SH1106_FLAG_CLEAR);
}

void SH1106_toggle_rect(OledHandle_t* holed, uint8_t x0, uint8_t x1, uint8_t y0, uint8_t y1)
{
    if (x0 > x1) { uint8_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { uint8_t t = y0; y0 = y1; y1 = t; }

    for (uint8_t y = y0; y <= y1; y++)
    {
        uint8_t yo = (y + SH1106_OFFSET_Y) % holed->height;

        for (uint8_t x = x0; x <= x1; x++)
        {
            uint8_t xo = (x + SH1106_OFFSET_X) % holed->width;
            uint16_t idx = xo + (yo / 8) * holed->width;
			holed->buffer[idx] ^= (1 << (yo % 8));
        }
    }
    SH1106_clear_flag(holed, SH1106_FLAG_CLEAR);
}


void SH1106_turn_on(OledHandle_t* holed)
{
	SH1106_send_cmd(holed, 0x8D);
	SH1106_send_cmd(holed, 0x14);
	SH1106_send_cmd(holed, 0xAF);
}

void SH1106_turn_off(OledHandle_t* holed)
{
	SH1106_send_cmd(holed, 0x8D);
	SH1106_send_cmd(holed, 0x10);
	SH1106_send_cmd(holed, 0xAE);
}
