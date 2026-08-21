#ifndef _ST77xx_H
#define _ST77xx_H

#include "./SYSTEM/sys/sys.h"
#include "./BSP/SPI/spi.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/TFT/res_img.h"

/*****************TFT参数设置*****************/
/*驱动芯片选择*/
#define _ST7789_
/*屏幕长宽设置*/
#define TFT_W 240
#define TFT_H 320
/*显示方向、颜色设置*/
#define RGBMODE RGB565
#define DIRECT 0xC0
/*屏幕端口设置*/
#define BL_GPIO     GPIOB
#define BL_PIN      GPIO_PIN_1
#define DC_GPIO     GPIOC
#define DC_PIN      GPIO_PIN_5
#define RST_GPIO    GPIOC
#define RST_PIN     GPIO_PIN_4
/*SPI设置*/
#define TFTSPI      SPI1
/***************TFT参数设置END ***************/

typedef struct
{
    const uint8_t *dotbuf;    //点阵一维指针
    uint8_t font_w;           //字符宽度像素
    uint8_t font_h;           //字符高度像素
    uint8_t line_byte;        //单行字节数 (font_w+7)/8
}TFT_FontTypeDef;

#define FONT_8X16    ((TFT_FontTypeDef){(const uint8_t *)font_8x16, 8, 16, (8+7)/8})
// #define FONT_10X20   ((TFT_FontTypeDef){(const uint8_t *)font_10x20,10,20,(10+7)/8})
// #define FONT_16X32   ((TFT_FontTypeDef){(const uint8_t *)font_16x32,16,32,(16+7)/8})

#define BL(x)       do{x?\
                        HAL_GPIO_WritePin(BL_GPIO, BL_PIN, GPIO_PIN_SET): \
                        HAL_GPIO_WritePin(BL_GPIO, BL_PIN, GPIO_PIN_RESET); \
                    }while(0) 
#define DC(x)       do{x?\
                        HAL_GPIO_WritePin(DC_GPIO, DC_PIN, GPIO_PIN_SET): \
                        HAL_GPIO_WritePin(DC_GPIO, DC_PIN, GPIO_PIN_RESET); \
                    }while(0) 
#define RST(x)      do{x?\
                        HAL_GPIO_WritePin(RST_GPIO, RST_PIN, GPIO_PIN_SET): \
                        HAL_GPIO_WritePin(RST_GPIO, RST_PIN, GPIO_PIN_RESET); \
                    }while(0) 

/* -------------------- 函数声明 -------------------- */
void tft_init(void);

void tft_WriteCommand(uint8_t data);
void tft_WriteData(uint8_t data);

void tft_SetArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void tft_SetALLArea(void);

void tft_Print16BitRGB(uint16_t rgb);
void tft_FillAllGram(uint16_t rgb);

void tft_PrintPoint(uint16_t x, uint16_t y, uint16_t rgb);
void tft_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t rgb);
void tft_DrawBox(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t rgb);

uint16_t rgb888_to_565(uint8_t r, uint8_t g, uint8_t b);

void tft_printPicture(uint16_t x0, uint16_t y0,const uint16_t *picture, uint16_t width, uint16_t height);

void tft_printChar_ex(uint16_t x0, uint16_t y0, char c, uint16_t rgb, TFT_FontTypeDef font);
void tft_print_ex(uint16_t x0, uint16_t y0, char *str, uint16_t rgb, TFT_FontTypeDef font);

void tft_print(uint16_t x0, uint16_t y0, char *str, uint16_t rgb);
void tft_printChar(uint16_t x0, uint16_t y0, char c, uint16_t rgb);

void tft_playGif(uint16_t x0, uint16_t y0, const uint16_t *gif_buf, uint8_t frame_cnt, uint16_t width, uint16_t height, uint32_t frame_delay_ms);

void tft_playGifLoop(uint16_t x0, uint16_t y0, const uint16_t *gif_buf, uint8_t frame_cnt, uint16_t width, uint16_t height, uint32_t loop_times, uint32_t frame_delay_ms);

void tft_playDotGif(uint16_t x0, uint16_t y0, const uint8_t *dot_gif_buf, uint16_t frame_cnt,
                    uint16_t width, uint16_t height, uint32_t frame_byte, uint32_t frame_delay_ms);

void tft_playDotGifLoop(uint16_t x0, uint16_t y0, const uint8_t *dot_gif_buf, uint16_t frame_cnt,
                        uint16_t width, uint16_t height, uint32_t frame_byte, uint32_t loop_times, uint32_t frame_delay_ms);

#ifdef  _ST7735_
#define RGB565 0x05
#define RGB666 0x06
#define RGB888 0x07
#elif defined _ST7789_
#define RGB565 0x55
#define RGB666 0x66
#define RGB888 0x77
#endif



#endif

