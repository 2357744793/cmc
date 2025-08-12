#ifndef SCREEN_H
#define SCREEN_H

#include <stdint.h>

#include "datetime.h"

#define CMD_READ_REG ((uint8_t)0x83)
#define CMD_WRITE_REG ((uint8_t)0x82)

// 触摸屏系统寄存器
#define REG_ADDR_PAGE_ID ((uint16_t)0x0014) // 当前页面地址寄存器
#define REG_ADDR_PAGE_SW ((uint16_t)0x0084) // 页面切换寄存器
#define REG_ADDR_ACK                                               \
    ((uint16_t)0x4f4b)     // 应答标志帧的索引位置和寄存器地址位置一致

// 触摸屏操作标志
#define FLAG_PAGE_SW ((uint16_t)0x5a01)

void init_buffer(uint8_t cmd, uint16_t addr);
void push_zeros(int l);
void push_register(const uint8_t *v, int l);
void push_data(const uint8_t *v, int l);
void push_value(uint32_t v, int l);
void send_buffer();
void send_register(uint16_t addr, const uint8_t *v, int l);
void send_value(uint16_t addr, uint32_t v, int l);
void send_pagesw(uint16_t page);
void send_reading_register(uint16_t addr, int l);
void send_RTC(DateTime *dateTime);
void send_text(uint16_t addr, const char *str);

uint8_t *build_screen_frame(uint8_t data);
uint8_t get_frame_length(uint8_t *data);
uint8_t get_cmd(uint8_t *data);
uint16_t get_reg_addr(uint8_t *data);
uint16_t get_word(uint8_t *data);
uint32_t get_dword(uint8_t *data);
float get_float(uint8_t *data);

#define PUSH_REGISTER(reg) push_register((const uint8_t *)&(reg), sizeof(reg))
#define SEND_REGISTER(addr, reg)                                \
    send_register((addr), (const uint8_t *)&(reg), sizeof(reg))
#define PUSH_VALUE(v) push_value((v), sizeof(v))
#define SEND_VALUE(addr, v) send_value((addr), (v), sizeof(v))

#endif
