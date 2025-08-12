#include "debugging.h"

#include <os.h>
#include <string.h>

#include "light.h"

#include "screen.h"
#include "uart_.h"

// 触摸屏通信串口协议
#define SOF_CODE1 ((uint8_t)0x5A)
#define SOF_CODE2 ((uint8_t)0xA5)
#define FRAME_LENGTH_INDEX (2) // 帧长度位置，长度不包括帧头
#define FRAME_CMD_INDEX (3)    // 命令位置
#define FRAME_ADDR_H_INDEX (4) // 寄存器地址位置，寄存器地址为2个字节，高位在前
#define FRAME_ADDR_L_INDEX (5) // 寄存器地址位置，寄存器地址为2个字节，高位在前
#define FRAME_DATA_INDEX (6)
#define FRAME_DATA_LENGTH_INDEX (6) // 数据长度
#define FRAME_DATA_START_INDEX (7) // 数据起始位置

#define UART_BUF_SIZE (256)

static uint8_t tx_buffer[UART_BUF_SIZE] = {0x5a, 0xa5};
static uint8_t rx_buffer[UART_BUF_SIZE];

static inline void
clean_buffer()
{
    tx_buffer[FRAME_LENGTH_INDEX] = 0;
}

static inline uint8_t *
next_position()
{
    return &tx_buffer[FRAME_CMD_INDEX] + tx_buffer[FRAME_LENGTH_INDEX];
}

static void
invert(const uint8_t *from, uint8_t *to, int l)
{
    int l_ = l;
    while (l_--) {
        to[l_] = from[l - l_ - 1];
    }
}

void
init_buffer(uint8_t cmd, uint16_t addr)
{
    tx_buffer[2] = 3;
    tx_buffer[3] = CMD_WRITE_REG;
    tx_buffer[4] = (uint8_t)(addr >> 8);
    tx_buffer[5] = (uint8_t)addr;
}

void
push_zeros(int l)
{
    if (l <= 0) {
        return;
    }
    memset(next_position(), 0, l);
    tx_buffer[FRAME_LENGTH_INDEX] += l;
}

void
push_register(const uint8_t *v, int l)
{
    invert(v, next_position(), l);
    tx_buffer[FRAME_LENGTH_INDEX] += l;
}

void
push_data(const uint8_t *v, int l)
{
    uint8_t *to = next_position();
    memcpy(to, v, l);
    tx_buffer[FRAME_LENGTH_INDEX] += l;
}

void
push_value(const uint32_t v, int l)
{
    assert(l <= 4);
    push_register((const uint8_t *)&v, l);
}

void
send_buffer()
{
    UART_SendData(
        SCREEN_UART_PORT, tx_buffer, next_position() - tx_buffer, _MODE_BLOCK
    );
}

void
send_register(uint16_t addr, const uint8_t *v, int l)
{
    init_buffer(CMD_WRITE_REG, addr);
    push_register(v, l);
    send_buffer();
}

void
send_value(uint16_t addr, uint32_t v, int l)
{
    init_buffer(CMD_WRITE_REG, addr);
    push_value(v, l);
    send_buffer();
}

void
send_pagesw(uint16_t page)
{
    init_buffer(CMD_WRITE_REG, REG_ADDR_PAGE_SW);
    PUSH_VALUE(FLAG_PAGE_SW);
    PUSH_REGISTER(page);
    send_buffer();
}

void
send_reading_register(uint16_t addr, int l)
{
    init_buffer(CMD_READ_REG, addr);
    PUSH_VALUE((uint8_t)l);
    send_buffer();
}

void
send_RTC(DateTime *dateTime)
{
    uint8_t data[8];

    data[0] = dateTime->year - 2000;
    data[1] = dateTime->month;
    data[2] = dateTime->date;
    data[3] = 0;
    data[4] = dateTime->hour;
    data[5] = dateTime->minute;
    data[6] = dateTime->second;
    data[7] = 0x0;

    init_buffer(CMD_WRITE_REG, 0x0010);
    push_data(data, sizeof(data));
    send_buffer();
}

void
send_text(uint16_t addr, const char *str)
{
    init_buffer(CMD_WRITE_REG, addr);
    push_data((const uint8_t *)str, strlen(str));
    send_buffer();
}

uint8_t *
build_screen_frame(uint8_t data)
{
    enum { SEARCH_SOF_CODE1 = 0, SEARCH_SOF_CODE2, SEARCH_FRAME_DATA };

    static uint8_t status = SEARCH_SOF_CODE1;
    static int cpf = 0; // current position in frame

    switch (status) {
    case SEARCH_SOF_CODE1:
        if (data != SOF_CODE1) {
            /* assert(0); */
            status = SEARCH_SOF_CODE1;
        } else {
            status = SEARCH_SOF_CODE2;
        }
        break;
    case SEARCH_SOF_CODE2:
        if (data != SOF_CODE2) {
            /* assert(0); */
            status = SEARCH_SOF_CODE1;
        } else {
            status = SEARCH_FRAME_DATA;
        }
        break;
    case SEARCH_FRAME_DATA:
        if (cpf == 0) {
            rx_buffer[0] = SOF_CODE1;
            rx_buffer[1] = SOF_CODE2;
            rx_buffer[2] = data;
	    cpf = 3;
        } else if (cpf == 3) {
	    if (data != 0x83) {
                cpf = 0;
                status = SEARCH_SOF_CODE1;
                return NULL;
	    }
	    rx_buffer[cpf++] = data;
	} else {
            rx_buffer[cpf++] = data;
            if (cpf-3 >= rx_buffer[2]) {
                cpf = 0;
                status = SEARCH_SOF_CODE1;
                return rx_buffer;
            }
        }
        break;
    }
    return NULL;
}

uint8_t
get_frame_length(uint8_t *data)
{
    return data[FRAME_LENGTH_INDEX];
}

uint8_t
get_cmd(uint8_t *data)
{
    return data[FRAME_CMD_INDEX];
}

uint16_t
get_reg_addr(uint8_t *data)
{
    return (data[FRAME_ADDR_H_INDEX] << 8) + data[FRAME_ADDR_L_INDEX];
}

uint16_t
get_word(uint8_t *data)
{
    return (data[FRAME_DATA_START_INDEX] << 8)
           + data[FRAME_DATA_START_INDEX + 1];
}

uint32_t
get_dword(uint8_t *data)
{
    return (data[FRAME_DATA_START_INDEX] << 24)
           + (data[FRAME_DATA_START_INDEX + 1] << 16)
           + (data[FRAME_DATA_START_INDEX + 2] << 8)
           + data[FRAME_DATA_START_INDEX + 3];
}

float
get_float(uint8_t *data)
{
    float f = 0;
    ((uint8_t *)&f)[0] = data[FRAME_DATA_START_INDEX + 3];
    ((uint8_t *)&f)[1] = data[FRAME_DATA_START_INDEX + 2];
    ((uint8_t *)&f)[2] = data[FRAME_DATA_START_INDEX + 1];
    ((uint8_t *)&f)[3] = data[FRAME_DATA_START_INDEX + 0];
    return f;
}
