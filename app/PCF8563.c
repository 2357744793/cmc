/*
 * PCF8563.c
 *
 *  Created on: 2019-5-23
 *      Author: lenovo
 */
#include <stdbool.h>

#include "PCF8563.h"
#include "i2c.h"
#include <os.h>

#define PCF8563_DEVICE (0xA2)
/*
 * PCF8563的读时序
 * 输入参数：dev:设备地址 PCF8563_DEVIDE
 *        addr：读地址
 *        len:长度加地址小于最大地址
 *        buff:读出的缓冲指针
 * 输出参数：TRUE:
 *        FALSE:
 */
uint8_t
PCF8563_ReadBytes(uint8_t dev, uint8_t addr, uint8_t len, uint8_t *buff)
{
    OS_ERR err;
    M0P_I2C_TypeDef *I2CX = M0P_I2C1;
    uint8_t *pu8Data = buff;
    uint32_t u32Len = len;

    en_result_t enRet = Error;
    uint8_t u8i = 0, u8State;

    OSTimeDly(50, OS_OPT_TIME_DLY, &err);

    I2C_SetFunc(I2CX, I2cStart_En);

    while (1) {
        while (0 == I2C_GetIrq(I2CX)) {
        }
        u8State = I2C_GetState(I2CX);
        switch (u8State) {
        case 0x08: ///< 已发送起始条件，将发送SLA+W
            I2C_ClearFunc(I2CX, I2cStart_En);
            I2C_WriteByte(I2CX, dev);
            break;
        case 0x18: ///< 已发送SLA+W,并接收到ACK
            I2C_WriteByte(I2CX, addr);
            break;
        case 0x28: ///< 已发送数据，接收到ACK,
                   ///< 此处是已发送从机内存地址u8Addr并接收到ACK
            I2C_SetFunc(I2CX, I2cStart_En); ///< 发送重复起始条件
            break;
        case 0x10: ///< 已发送重复起始条件
            I2C_ClearFunc(I2CX, I2cStart_En);
            I2C_WriteByte(I2CX, dev | 0x01); ///< 发送SLA+R，开始从从机读取数据
            break;
        case 0x40: ///< 已发送SLA+R，并接收到ACK
            if (u32Len > 1) {
                I2C_SetFunc(I2CX, I2cAck_En); ///< 使能主机应答功能
            }
            break;
        case 0x50: ///< 已接收数据字节，并已返回ACK信号
            pu8Data[u8i++] = I2C_ReadByte(I2CX);
            if (u8i == u32Len - 1) {
                I2C_ClearFunc(
                    I2CX, I2cAck_En
                ); ///< 已接收到倒数第二个字节，关闭ACK应答功能
            }
            break;
        case 0x58: ///< 已接收到最后一个数据，NACK已返回
            pu8Data[u8i++] = I2C_ReadByte(I2CX);
            I2C_SetFunc(I2CX, I2cStop_En); ///< 发送停止条件
            break;
        case 0x38: ///< 在发送地址或数据时，仲裁丢失
            I2C_SetFunc(I2CX, I2cStart_En); ///< 当总线空闲时发起起始条件
            break;
        case 0x48: ///< 发送SLA+R后，收到一个NACK
            I2C_SetFunc(I2CX, I2cStop_En); ///< 发送停止条件
            I2C_SetFunc(I2CX, I2cStart_En); ///< 发送起始条件
            break;
        default:
            I2C_SetFunc(I2CX, I2cStart_En); ///< 其他错误状态，重新发送起始条件
            break;
        }
        I2C_ClearIrq(I2CX); ///< 清除中断状态标志位
        if (u8i == u32Len) ///< 数据全部读取完成，跳出while循环
        {
            break;
        }
    }
    enRet = Ok;
    return enRet;
}

/*
 * PCF8563的写时序
 * 输入参数：dev:设备地址 PCF8563_DEVIDE
 *        addr：写地址
 *        len:长度加地址小于最大地址
 *        buff:写入的缓冲指针
 * 输出参数：TRUE:
 *        FALSE:
 */
uint8_t
PCF8563_WriteBytes(uint8_t dev, uint8_t addr, uint8_t len, uint8_t *buff)
{
    OS_ERR err;
    M0P_I2C_TypeDef *I2CX = M0P_I2C1;
    const uint8_t *pu8Data = buff;
    uint32_t u32Len = len;

    en_result_t enRet = Error;
    uint8_t u8i = 0, u8State, u8Flag = 0;
    OSTimeDly(50, OS_OPT_TIME_DLY, &err);

    I2C_SetFunc(I2CX, I2cStart_En);
    while (1) {
        while (0 == I2C_GetIrq(I2CX)) {
            ;
        }
        u8State = I2C_GetState(I2CX);
        switch (u8State) {
        case 0x08: ///< 已发送起始条件
            I2C_ClearFunc(I2CX, I2cStart_En);
            I2C_WriteByte(I2CX, dev); ///< 从设备地址发送
            break;
        case 0x18: ///< 已发送SLA+W，并接收到ACK
            I2C_WriteByte(I2CX, addr);
            break;
        case 0x28: ///< 上一次发送数据后接收到ACK
            if (u8i < u32Len) {
                I2C_WriteByte(I2CX, pu8Data[u8i++]); ///< 继续发送数据
            } else {
                I2C_SetFunc(I2CX, I2cStop_En); ///< 出停止条件
                u8Flag = TRUE;
            }
            break;
        case 0x20: ///< 上一次发送SLA+W后，收到NACK
        case 0x38: ///< 上一次在SLA+读或写时丢失仲裁
            I2C_SetFunc(I2CX, I2cStart_En); ///< 当I2C总线空闲时发送起始条件
            break;
        case 0x30: ///< 已发送I2Cx_DATA中的数据，收到NACK，将传输一个STOP条件
            I2C_SetFunc(I2CX, I2cStop_En); ///< 发送停止条件
            break;
        default:
            break;
        }

        I2C_ClearIrq(I2CX); ///< 清除中断状态标志位

        if (u8Flag == TRUE) ///< 数据发送完成
        {
            break;
        }
    }
    enRet = Ok;
    return enRet;
}

uint8_t
bBCD2HEX(uint8_t bcd)
{
    uint8_t hex;
    hex = (bcd & 0x0f) + (bcd >> 4) * 10;
    return hex;
}

uint8_t
bHEX2BCD(uint8_t hex)
{
    uint8_t bcd;
    bcd = (hex % 10) + ((hex / 10) << 4);
    return bcd;
}

/*
 * 十进制时间日期转换为BCD
 * 输入参数：DateTime
 * 输出参数：
 */
void
Time_hex2bcd(DateTime *dt)
{
    dt->second = bHEX2BCD(dt->second);
    dt->minute = bHEX2BCD(dt->minute);
    dt->hour = bHEX2BCD(dt->hour);
    dt->date = bHEX2BCD(dt->date);
    dt->dayOfWeek = bHEX2BCD(dt->dayOfWeek);
    dt->month = bHEX2BCD(dt->month);
    dt->year = bHEX2BCD(dt->year % 100);
}

/*
 * BCD时间日期转换为十进制
 * 输入参数：DateTime
 * 输出参数：
 */
void
Time_bcd2hex(DateTime *dt)
{
    dt->second = bBCD2HEX(dt->second);
    dt->minute = bBCD2HEX(dt->minute);
    dt->hour = bBCD2HEX(dt->hour);
    dt->date = bBCD2HEX(dt->date);
    dt->dayOfWeek = bBCD2HEX(dt->dayOfWeek);
    dt->month = bBCD2HEX(dt->month);
    dt->year = bBCD2HEX(dt->year);
    dt->year += 2000;
}

/*
 * PCF8563 读时间日期，返回为十进制，年只十位和个位；百千位为0
 * 输入参数：DateTime
 * 输出参数：
 */
void
readRTC(DateTime *dateTime) // 用于获取实时时钟数据，
{
    uint8_t data[7] = {0};

    PCF8563_ReadBytes(PCF8563_DEVICE, PCF8563_VL_SEC, 7, (uint8_t *)data);

    // BCD
    dateTime->second = data[0] & 0x7f;
    dateTime->minute = data[1] & 0x7f;
    dateTime->hour = data[2] & 0x3f;
    dateTime->date = data[3] & 0x3f;
    dateTime->dayOfWeek = data[4] & 0x07;
    dateTime->month = data[5] & 0x1f;
    dateTime->year = data[6] & 0xff;

    if (data[5] & 0x80) // 超出99年，year清为00
    {
    }
    Time_bcd2hex(dateTime);
}

/*
 * PCF8563 写时间日期，输入为十进制
 * 输入参数：DateTime
 * 输出参数：
 */
void
writeRTC(const DateTime *dateTime) // 用于设置实时时钟数据。
{
    uint8_t data[7] = {0};

    // BCD
    data[0] = 0x7f & bHEX2BCD(dateTime->second);
    data[1] = 0x7f & bHEX2BCD(dateTime->minute);
    data[2] = 0x3f & bHEX2BCD(dateTime->hour);
    data[3] = 0x3f & bHEX2BCD(dateTime->date);
    data[4] = 0x07 & bHEX2BCD(dateTime->dayOfWeek);
    data[5] = 0x1f & bHEX2BCD(dateTime->month);
    data[6] = 0xff & bHEX2BCD((uint8_t)(dateTime->year % 100));

    // 防止模拟IIC操作时被任务调度打断
    PCF8563_WriteBytes(PCF8563_DEVICE, PCF8563_VL_SEC, 7, (uint8_t *)data);
}
