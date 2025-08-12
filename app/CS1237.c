#include "CS1237.h"
#include "datatype.h"
#include "ddl.h"
#include "gpio.h"
#include <cpu.h>

// 定义 CS1237 的时钟引脚和数据引脚
#define WRITE_CONF (0x65)
#define READ_CONF (0x56)
#define WAIT_TIME (10000)

#define CS1237_CLK_PORT GpioPortB
#define CS1237_CLK_PIN GpioPin8
#define CS1237_DOUT_PORT GpioPortB
#define CS1237_DOUT_PIN GpioPin9

#define CS1237_SCK_DIR_OUT()                            \
    SetBit(                                             \
        ((uint32_t)&M0P_GPIO->PADIR + CS1237_CLK_PORT), \
        CS1237_CLK_PIN,                                 \
        (boolean_t)GpioDirOut                           \
    )
#define CS1237_MOSI_DIR_OUT()                            \
    SetBit(                                              \
        ((uint32_t)&M0P_GPIO->PADIR + CS1237_DOUT_PORT), \
        CS1237_DOUT_PIN,                                 \
        (boolean_t)GpioDirOut                            \
    )
#define CS1237_MISO_DIR_IN()                             \
    SetBit(                                              \
        ((uint32_t)&M0P_GPIO->PADIR + CS1237_DOUT_PORT), \
        CS1237_DOUT_PIN,                                 \
        (boolean_t)GpioDirIn                             \
    )

#define CS1237_SCK(X)                                       \
    (X > 0) ? Gpio_SetIO(CS1237_CLK_PORT, CS1237_CLK_PIN) : \
              Gpio_ClrIO(CS1237_CLK_PORT, CS1237_CLK_PIN)
#define CS1237_MOSI(X)                                        \
    (X > 0) ? Gpio_SetIO(CS1237_DOUT_PORT, CS1237_DOUT_PIN) : \
              Gpio_ClrIO(CS1237_DOUT_PORT, CS1237_DOUT_PIN)

#define CS1237_MISO_GET() Gpio_GetInputIO(CS1237_DOUT_PORT, CS1237_DOUT_PIN)
#define CS1237_RDY_STATE Gpio_GetInputIO(CS1237_CLK_PORT, CS1237_CLK_PIN)
#define CS1237_ONE_CLOCK \
    do {                 \
        CS1237_SCK(1);   \
        CS1237_Delay;    \
        CS1237_SCK(0);   \
        CS1237_Delay;    \
    } while (0)
#define CS1237_Delay delay10us(1)
CS1237Status_t cs1237;

/*
 * cs1237输入7位order
 * 输入参数：7位命令字
 * 输出参数：无
 * 说明：
 */

static void
cs1237_order(uint8_t order)
{
    uint8_t i = 0;
    for (i = 0; i < 7; i++) {
        CS1237_SCK(1);
        if (order & 0x40) {
            CS1237_MOSI(1);
        } else {
            CS1237_MOSI(0);
        }
        order <<= 1;
        CS1237_Delay;
        CS1237_SCK(0);
        CS1237_Delay;
    }
}

/*
 * cs1237等待DOUT拉低
 * 输入参数：无
 * 输出参数：
 * 说明：
 */

uint8_t
cs1237_wait_low()
{
    uint32_t i = 0;
    i = WAIT_TIME;
    while (i--) {
        if (CS1237_RDY_STATE == 0) {
            return 1;
        }
        CS1237_Delay;
    }
    return 0;
}

/*
 * cs1237读AD值，24位
 * 输入参数：res地址
 * 输出参数：res为TRUE:读成功
 * 说明：返回AD值
 */

static uint32_t
cs1237ReadAdcValue()
{
    uint16_t i;
    uint32_t data;
    CS1237_SCK(0);
    CS1237_MISO_DIR_IN();

    data = 0;
    CS1237_Delay;
    for (i = 0; i < 24; i++) {
        CS1237_SCK(1);
        CS1237_Delay;
        if (CS1237_MISO_GET() == 1) {
            data |= (0x800000 >> i); // 24位
        }
        CS1237_SCK(0);
        CS1237_Delay;
    }

    // 第25到27位时钟
    for (i = 0; i < 3; i++) {
        CS1237_ONE_CLOCK;
    }

    return data;
}

/*
 * cs1237设配置寄存器
 * 输入参数：配置寄存器值
 * 输出参数：无
 * 说明：1，0
 */
uint8_t
cs1237SetRegister(uint8_t reg)
{
    uint16_t i = 0;
    CS1237_SCK(0);

    CS1237_MISO_DIR_IN();

    CS1237_Delay;

    for (i = 0; i < 29; i++) {
        CS1237_ONE_CLOCK;
    }
    // DOUT输出高
    CS1237_MOSI_DIR_OUT();

    // 第30到36时钟 输入命令字
    cs1237_order(WRITE_CONF);

    // 第37个时钟，DOUT输出
    CS1237_ONE_CLOCK;

    // 第38到45时钟 写配置寄存器值
    for (i = 0; i < 8; i++) {
        CS1237_SCK(1);
        if (reg & 0x80) {
            CS1237_MOSI(1);
        } else {
            CS1237_MOSI(0);
        }
        reg <<= 1;
        CS1237_Delay;
        CS1237_SCK(0);
        CS1237_Delay;
    }

    // 第46个时钟，DOUT输出高电平
    CS1237_MISO_DIR_IN();
    CS1237_ONE_CLOCK;

    return 1;
}

/*
 * 输入：
 * 输出：
 * 描述：设置CS1237的PGA放大倍数
 */

void
setCS1237Pga(uint8_t sel)
{
    switch (sel) {
    case 0:
        cs1237.pga = PGA_1;
        break;
    case 1:
        cs1237.pga = PGA_2;
        break;
    case 2:
        cs1237.pga = PGA_64;
        break;
    case 3:
        cs1237.pga = PGA_128;
        break;

    default:
        cs1237.pga = PGA_128;
        break;
    }
    cs1237.cmd = CS1237_WRITE_REG;
}

/*
 * 输入：
 * 输出：
 * 描述：设置CS1237的采样率
 */
void
setCS1237Speed(uint8_t sel)
{
    if (0 == sel) {
        cs1237.speed = SPEED_10;
    } else if (1 == sel) {
        cs1237.speed = SPEED_40;
    } else {
        // 默认转换率
        cs1237.speed = SPEED_10;
    }
    cs1237.cmd = CS1237_WRITE_REG;
}

/*
 * cs1237读配置寄存器
 * 输入参数：配置寄存器变量地址
 * 输出参数：配置寄存器值
 * 说明：TRUE，FALSE
 */
uint8_t
cs1237ReadRegister(uint8_t *ok)
{
    uint8_t reg;
    uint16_t i;

    CS1237_SCK(0);
    CS1237_MISO_DIR_IN();

    CS1237_Delay;
    for (i = 0; i < 29; i++) {
        CS1237_ONE_CLOCK;
    }
    // 第29个时钟，DOUT输出高电平
    CS1237_MOSI_DIR_OUT();

    // 第30到36时钟 输入命令字
    cs1237_order(READ_CONF);

    // 第37个时钟，DOUT输入
    CS1237_MISO_DIR_IN();
    CS1237_ONE_CLOCK;

    reg = 0;
    // 第38到45时钟 读配置寄存器值
    for (i = 0; i < 8; i++) {
        CS1237_SCK(1);
        CS1237_Delay;
        if (CS1237_MISO_GET()) {
            reg |= (0x80 >> i);
        }
        CS1237_SCK(0);
        CS1237_Delay;
    }
    CS1237_MISO_DIR_IN();
    CS1237_ONE_CLOCK;

    return reg;
}

/*
 * 输入：
 * 输出：
 * 描述：cs1237工作模式设定
 */
void
cs1237PowerControl(uint8_t cmd)
{
    // sclk保持高电平100us以上，cs1237进入power down模式
    // sclk从高电平转换到低电平并保持10us以上，cs1237进入正常工作模式
    if (cmd == CS1237_POWER_DOWN) {
        CS1237_SCK(1);
        delay10us(10);
    } else {
        CS1237_SCK(0);
        delay10us(1);
    }
}

/*
 * 输入：
 * 输出：
 * 描述：初始化cs1237的状态
 */
void
initCS1237Status(void)
{
    uint8_t reg;

    cs1237.regUpdate = FALSE;
    cs1237.resultUpdate = FALSE;
    cs1237.cmd = CS1237_READ_RESULT;
    cs1237.idle = TRUE;
    cs1237.result = 0;
    cs1237.pga = PGA_128;
    // PGA、输出速率在拉力机控制任务中的初始化拉力机中定义
    reg = REFO_ON | cs1237.speed | cs1237.pga | CH_A;
    writeCS1237Register(reg);
}

/*
 * 输入：reg-寄存器配置值
 * 输出：
 * 描述：发起cs1237写寄存器操作，将在一下个DRDY信号有效时，写入该寄存器的值
 */
void
writeCS1237Register(uint8_t reg)
{
    cs1237.reg = reg;
    cs1237.cmd = CS1237_WRITE_REG;
}

/*
 * 输入：
 * 输出：
 * 描述：发起cs1237读取寄存器操作，将在一下个DRDY信号有效时，读取寄存器的值（未使用）
 */
uint8_t
readCS1237Register(uint8_t *ok)
{
    uint8_t reg;

    if (cs1237.regUpdate) {
        reg = cs1237.reg;
        cs1237.regUpdate = FALSE;

        if (ok) {
            *ok = TRUE;
        }
    } else {
        reg = 0xff;

        if (ok) {
            *ok = FALSE;
        }
    }

    return reg;
}

/*
 * 输入：
 * 输出：int32 cs1237转化结果
 * 描述：获取cs1237的转化结果
 */
int32_t
readCS1237ConvertResult()
{
    static int32_t result;

    if (cs1237.resultUpdate) {
        result = cs1237.result;
    }
    return result;
}

BOOL
adcFilter(uint32_t in, int32_t *out)
{
    if (in & 0x800000) {
        in |= 0xff000000;
    }

    in &= 0xfffffff0;

    if (out) {
        *out = (int32_t)in;
    }

    return TRUE;
}

void
operateCS1237(void)
{
    BOOL ok = 0;
    UINT8 cmd;
    UINT8 reg;
    UINT32 result;
    INT32 out;

    cmd = cs1237.cmd;

    switch (cmd) {
    case CS1237_READ_REG:
        reg = cs1237ReadRegister(&ok);

        if (ok) {
            if (reg == cs1237.reg) {
                cs1237.cmd = CS1237_READ_RESULT;
            }

            cs1237.reg = reg;
            cs1237.regUpdate = TRUE;
        } else {
            cs1237.cmd = CS1237_WRITE_REG;
        }
        break;
    case CS1237_WRITE_REG:
        cs1237.reg = REFO_ON | cs1237.speed | cs1237.pga | CH_A;
        cs1237SetRegister(cs1237.reg);
        cs1237.cmd = CS1237_READ_RESULT; // 写入寄存器后，切换到读转换值命令
        break;
    case CS1237_READ_RESULT:
        result = cs1237ReadAdcValue();

        adcFilter(result, &out);
        cs1237.resultUpdate = TRUE;
        cs1237.result = out;
        break;
    default:
        break;
    }

    cs1237.idle = TRUE;
}
