#ifndef CS1237_H_
#define CS1237_H_

#include "ddl.h"
#include "gpio.h"

#define CS1237_POWER_DOWN (0x01)
#define CS1237_POWER_ON (0x0)

// 配置寄存器
#define REFO_ON (0 << 6)
#define REFO_OFF (1 << 6)

#define SPEED_10 (0 << 4)
#define SPEED_40 (1 << 4)
#define SPEED_640 (2 << 4)
#define SPEED_1280 (3 << 4)

#define PGA_1 (0 << 2)
#define PGA_2 (1 << 2)
#define PGA_64 (2 << 2)
#define PGA_128 (3 << 2)

#define CH_A (0)
#define CH_REVER (1)
#define CH_TEMP (2)
#define CH_SHORT (3)

#define CS1237_READ_REG ((uint8_t)0x01)
#define CS1237_WRITE_REG ((uint8_t)0x02)
#define CS1237_READ_RESULT ((uint8_t)0x03)

typedef struct {
    uint8_t idle;         // 是否空闲
    uint8_t regUpdate;    // 寄存器值更新
    uint8_t resultUpdate; // 转换值更新标志
    uint8_t pga;          // pga放大倍数
    uint8_t speed;        // ADC采样率
    uint8_t cmd;          // 操作状态
    uint8_t reg;          // 读取到寄存器值
    int32_t result;       // adc转换值
} CS1237Status_t;

uint8_t cs1237_wait_low();
void setCS1237Pga(uint8_t sel);
void setCS1237Speed(uint8_t sel);
uint8_t cs1237ReadRegister(uint8_t *ok);
void cs1237PowerControl(uint8_t cmd);
void initCS1237Status(void);
void writeCS1237Register(uint8_t reg);
uint8_t readCS1237Register(uint8_t *ok);
int32_t readCS1237ConvertResult();
void operateCS1237(void);

#endif
