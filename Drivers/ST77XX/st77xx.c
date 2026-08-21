#include "./BSP/TFT/st77xx.h"

//寄存器直接发送，仅等待TXE，不处理接收，避开HAL库RXNE等待逻辑
static inline void spi_write_reg(uint8_t data)
{
    while(!(TFTSPI->SR & SPI_SR_TXE));
    TFTSPI->DR = data;
}

static inline void tft_WriteData_Continuous(uint8_t data)
{
    spi_write_reg(data);
}

void tft_init(void)
{
    spi_tft_init();

    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef gpio_init_struct;
    gpio_init_struct.Mode   = GPIO_MODE_OUTPUT_PP;
    gpio_init_struct.Pull   = GPIO_PULLUP;
    gpio_init_struct.Speed  = GPIO_SPEED_FREQ_HIGH;

    gpio_init_struct.Pin    = BL_PIN;
    HAL_GPIO_Init(BL_GPIO, &gpio_init_struct);

    gpio_init_struct.Pin    = DC_PIN;
    HAL_GPIO_Init(DC_GPIO, &gpio_init_struct);

    gpio_init_struct.Pin    = RST_PIN;
    HAL_GPIO_Init(RST_GPIO, &gpio_init_struct);

    BL(1);
    RST(1);
    /*软复位*/
    tft_WriteCommand(0x01);
    delay_ms(120);
    /*退出休眠*/
    tft_WriteCommand(0x11);
    delay_ms(120);
    /*设置扫描方向*/
    tft_WriteCommand(0x36);
    tft_WriteData(DIRECT);
    /*像素格式 16bit RGB565*/
    tft_WriteCommand(0x3A);
    tft_WriteData(RGBMODE);
    /*颜色取反*/
    tft_WriteCommand(0x21);
    /*开启显示*/
    tft_WriteCommand(0x29);

    tft_FillAllGram(rgb888_to_565(255,255,255));
    delay_ms(200);
    tft_FillAllGram(rgb888_to_565(255,0,0));
    delay_ms(200);
    tft_FillAllGram(rgb888_to_565(0,255,0));
    delay_ms(200);
    tft_FillAllGram(rgb888_to_565(0,0,255));
    delay_ms(200);
    tft_FillAllGram(rgb888_to_565(0,0,0));
}

void tft_WriteCommand(uint8_t data)
{
    DC(0);
    TFTCS(0);
    spi_write_reg(data);
    while(!(TFTSPI->SR & SPI_SR_TXE));
    TFTCS(1);
}

void tft_WriteData(uint8_t data)
{
    DC(1);
    TFTCS(0);
    spi_write_reg(data);
    while(!(TFTSPI->SR & SPI_SR_TXE));
    TFTCS(1);
}

void tft_SetArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    tft_WriteCommand(0x2A);
    tft_WriteData((x0 >> 8) & 0xFF);
    tft_WriteData(x0 & 0xFF);
    tft_WriteData((x1 >> 8) & 0xFF);
    tft_WriteData(x1 & 0xFF);

    tft_WriteCommand(0x2B);
    tft_WriteData((y0 >> 8) & 0xFF);
    tft_WriteData(y0 & 0xFF);
    tft_WriteData((y1 >> 8) & 0xFF);
    tft_WriteData(y1 & 0xFF);

    tft_WriteCommand(0x2C);
}

void tft_SetALLArea(void)
{
    tft_SetArea(0,0,TFT_W-1, TFT_H-1);
}

static inline void tft_Print16BitRGB_Continuous(uint16_t rgb)
{
    uint8_t high = (rgb >> 8) & 0xFF;
    uint8_t low  = rgb & 0xFF;
    tft_WriteData_Continuous(high);
    tft_WriteData_Continuous(low);
}

void tft_Print16BitRGB(uint16_t rgb)
{
    uint8_t high = (rgb >> 8) & 0xFF;
    uint8_t low  = rgb & 0xFF;
    tft_WriteData(high);
    tft_WriteData(low);
}

void tft_FillAllGram(uint16_t rgb)
{
    uint16_t x,y;
    tft_SetALLArea();

    DC(1);
    TFTCS(0);

    for(y = 0; y < TFT_H; y++)
    {
        for(x = 0; x < TFT_W; x++)
        {
            tft_Print16BitRGB_Continuous(rgb);
        }
    }
    while(!(TFTSPI->SR & SPI_SR_TXE));
    TFTCS(1);
}

void tft_PrintPoint(uint16_t x, uint16_t y, uint16_t rgb)
{
    tft_SetArea(x,y,x,y);
    tft_Print16BitRGB(rgb);
}

void tft_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t rgb)
{
    int16_t dx = x1 - x0;
    int16_t dy = y1 - y0;

    int16_t sx = 1;
    int16_t sy = 1;

    if(dx < 0)
    {
        sx = -1;
        dx = -dx;
    }
    if(dy < 0)
    {
        sy = -1;
        dy = -dy;
    }

    int16_t err = dx - dy;
    uint16_t x = x0;
    uint16_t y = y0;

    while(1)
    {
        tft_PrintPoint(x, y, rgb);
        if(x == x1 && y == y1) break;

        int16_t e2 = 2 * err;
        if(e2 > -dy)
        {
            err -= dy;
            x += sx;
        }
        if(e2 < dx)
        {
            err += dx;
            y += sy;
        }
    }
}

void tft_DrawBox(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t rgb)
{
    tft_DrawLine(x0, y0, x1, y0, rgb);
    tft_DrawLine(x0, y0, x0, y1, rgb);
    tft_DrawLine(x1, y0, x1, y1, rgb);
    tft_DrawLine(x0, y1, x1, y1, rgb);
}

uint16_t rgb888_to_565(uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t r5 = (r >> 3) & 0x1F;
    uint16_t g6 = (g >> 2) & 0x3F;
    uint16_t b5 = (b >> 3) & 0x1F;
    return (r5 << 11) | (g6 << 5) | b5;
}

void tft_printPicture(uint16_t x0, uint16_t y0,const uint16_t *picture, uint16_t width, uint16_t height)
{
    uint16_t x,y;
    tft_SetArea(x0,y0,x0+width-1,y0+height-1);

    DC(1);
    TFTCS(0);

    for(y = 0; y < height; y++)
    {
        for(x = 0; x < width; x++)
        {
            tft_Print16BitRGB_Continuous(picture[y*width + x]);
        }
    }
    while(!(TFTSPI->SR & SPI_SR_TXE));
    TFTCS(1);
}

void tft_printChar_ex(uint16_t x0, uint16_t y0, char c, uint16_t rgb, TFT_FontTypeDef font)
{
    uint8_t b;
    if(c < ' ' || c > '~')
    {
        c = ' ';
    }
    b = c - ' ';

    uint16_t char_total_byte = font.font_h * font.line_byte;
    const uint8_t *dot_ptr = font.dotbuf + b * char_total_byte;

    uint16_t x,y;
    for(y = 0; y < font.font_h; y++)
    {
        for(x = 0; x < font.font_w; x++)
        {
            uint16_t byte_idx = y * font.line_byte + (x / 8U);
            uint8_t bit_pos = 7U - (x % 8U);
            uint8_t bit = (dot_ptr[byte_idx] >> bit_pos) & 0x01;
            if(bit)
            {
                tft_PrintPoint(x0 + x, y0 + y, rgb);
            }
        }
    }
}

void tft_print_ex(uint16_t x0, uint16_t y0, char *str, uint16_t rgb, TFT_FontTypeDef font)
{
    while(*str != '\0')
    {
        tft_printChar_ex(x0, y0, *str, rgb, font);
        x0 += font.font_w;
        str++;
    }
}

void tft_print(uint16_t x0, uint16_t y0, char *str, uint16_t rgb)
{
    tft_print_ex(x0, y0, str, rgb, FONT_8X16);
}

void tft_printChar(uint16_t x0, uint16_t y0, char c, uint16_t rgb)
{
    tft_printChar_ex(x0, y0, c, rgb, FONT_8X16);
}

/**
 * @brief 播放预存 RGB565 动图数组
 * 
 * @param x0        显示区域起始 X
 * @param y0        显示区域起始 Y
 * @param gif_buf   动图数组，结构为 const uint16_t gif_frames[frame_cnt][width * height]
 * @param frame_cnt 总帧数
 * @param width     单帧图像宽度
 * @param height    单帧图像高度
 * @param frame_delay_ms 每帧之间的延时，单位 ms，用于缓解撕裂
 * 
 * @note  gif_buf 单帧像素顺序必须为 width × height，RGB565 格式
 *        内部会自动设置矩形区域 x0,y0 到 x0+width-1,y0+height-1
 */
void tft_playGif(uint16_t x0, uint16_t y0, const uint16_t *gif_buf, uint8_t frame_cnt, uint16_t width, uint16_t height, uint32_t frame_delay_ms)
{
    uint8_t frame_idx;
    uint32_t i;
    uint16_t x1 = x0 + width - 1;
    uint16_t y1 = y0 + height - 1;
    uint32_t pixel_count = (uint32_t)width * height;

    for(frame_idx = 0; frame_idx < frame_cnt; frame_idx++)
    {
        // 设置当前帧显示区域
        tft_SetArea(x0, y0, x1, y1);

        DC(1);
        TFTCS(0);

        // 连续爆发发送当前帧所有像素
        for(i = 0; i < pixel_count; i++)
        {
            uint32_t offset = (uint32_t)frame_idx * pixel_count + i;
            uint16_t rgb = gif_buf[offset];

            uint8_t high = (rgb >> 8) & 0xFFU;
            uint8_t low  = rgb & 0xFFU;

            tft_WriteData_Continuous(high);
            tft_WriteData_Continuous(low);
        }

        // 等待当前帧最后一个字节完全发送完毕
        while(TFTSPI->SR & SPI_SR_BSY);

        TFTCS(1);

        // 帧间隔延时，简单缓解撕裂
        if(frame_delay_ms > 0)
        {
            HAL_Delay(frame_delay_ms);
        }
    }
}

/**
 * @brief 循环播放预存 RGB565 动图数组
 * 
 * @param x0        显示区域起始 X
 * @param y0        显示区域起始 Y
 * @param gif_buf   动图数组
 * @param frame_cnt 总帧数
 * @param width     单帧图像宽度
 * @param height    单帧图像高度
 * @param loop_times 循环次数，0 表示无限循环
 * @param frame_delay_ms 每帧之间的延时，单位 ms
 */
void tft_playGifLoop(uint16_t x0, uint16_t y0, const uint16_t *gif_buf, uint8_t frame_cnt, uint16_t width, uint16_t height, uint32_t loop_times, uint32_t frame_delay_ms)
{
    uint32_t loop = 0;

    while(1)
    {
        tft_playGif(x0, y0, gif_buf, frame_cnt, width, height, frame_delay_ms);

        loop++;

        if(loop_times != 0 && loop >= loop_times)
        {
            break;
        }
    }
}

/**
 * @brief 播放预存 1bit位模单色动图数组(阳码 bit=1亮(0xFFFF), bit=0暗(0x0000))
 *
 * @param x0            显示区域起始 X
 * @param y0            显示区域起始 Y
 * @param dot_gif_buf   位模动图数组，结构 const uint8_t dot_gif_buf[frame_cnt][frame_byte]
 *                      一维指针访问，横向逐行扫描阳码位模
 * @param frame_cnt     总帧数
 * @param width         单帧图像宽度
 * @param height        单帧图像高度
 * @param frame_byte    单帧字节数 = (width * height + 7U) / 8U
 * @param frame_delay_ms 每帧之间的延时，单位 ms，用于缓解撕裂
 *
 * @note  内部会自动设置矩形区域 x0,y0 到 x0+width-1,y0+height-1
 *        bit=1输出白色0xFFFF，bit=0输出黑色0x0000
 */
void tft_playDotGif(uint16_t x0, uint16_t y0, const uint8_t *dot_gif_buf, uint16_t frame_cnt,
                    uint16_t width, uint16_t height, uint32_t frame_byte, uint32_t frame_delay_ms)
{
    uint16_t frame_idx;
    uint32_t byte_idx;
    uint16_t x1 = x0 + width - 1;
    uint16_t y1 = y0 + height - 1;

    for(frame_idx = 0; frame_idx < frame_cnt; frame_idx++)
    {
        tft_SetArea(x0, y0, x1, y1);

        DC(1);
        TFTCS(0);

        // 当前帧在数组内的字节偏移
        uint32_t frame_base = (uint32_t)frame_idx * frame_byte;

        for(byte_idx = 0; byte_idx < frame_byte; byte_idx++)
        {
            uint8_t byte_val = dot_gif_buf[frame_base + byte_idx];

            for(uint8_t bit_mask = 0x80U; bit_mask != 0U; bit_mask >>= 1U)
            {
                if(byte_val & bit_mask)
                {
                    tft_WriteData_Continuous(0xFFU);
                    tft_WriteData_Continuous(0xFFU);
                }
                else
                {
                    tft_WriteData_Continuous(0x00U);
                    tft_WriteData_Continuous(0x00U);
                }
            }
        }

        while(TFTSPI->SR & SPI_SR_BSY);
        TFTCS(1);

        if(frame_delay_ms > 0U)
        {
            HAL_Delay(frame_delay_ms);
        }
    }
}

/**
 * @brief 循环播放预存1bit位模单色动图数组
 *
 * @param x0            显示区域起始 X
 * @param y0            显示区域起始 Y
 * @param dot_gif_buf   位模动图数组 const uint8_t dot_gif_buf[frame_cnt][frame_byte]
 * @param frame_cnt     总帧数
 * @param width         单帧图像宽度
 * @param height        单帧图像高度
 * @param frame_byte    单帧字节数 = (width * height + 7U) / 8U
 * @param loop_times    循环次数，0代表无限循环
 * @param frame_delay_ms 每帧之间的延时，单位 ms，提示，SPI满速传输大概5kb/ms
 */
void tft_playDotGifLoop(uint16_t x0, uint16_t y0, const uint8_t *dot_gif_buf, uint16_t frame_cnt,
                        uint16_t width, uint16_t height, uint32_t frame_byte, uint32_t loop_times, uint32_t frame_delay_ms)
{
    uint32_t loop = 0U;
    while(1)
    {
        tft_playDotGif(x0, y0, dot_gif_buf, frame_cnt, width, height, frame_byte, frame_delay_ms);
        loop++;
        if((loop_times != 0U) && (loop >= loop_times))
        {
            break;
        }
    }
}

