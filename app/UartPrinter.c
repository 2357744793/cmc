/*
 * 文件名称：UartPrinter.h
 * 最后修改：
 * 功能说明：串口打印机操作模块
 */

#include "uart_.h"

#include "UartPrinter.h"

static UINT8 priterBuffer[4] = {0};

/*
 * 参数：
 * 返回：
 * 说明：初始化打印机
 */
void
initPrinter(void)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x40;

    UART_SendData(PRINTER_PORT, priterBuffer, 2, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：复位打印机设置到开机时的默认状态
 */
void
resetPrinter(void)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x40;

    UART_SendData(PRINTER_PORT, priterBuffer, 2, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印机模式
 */
void
setPrinterMode(UINT8 mode)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x21;
    priterBuffer[2] = mode;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印机字符字体
 */
void
setPrinterFont(UINT8 font)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x4d;
    priterBuffer[2] = font;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置汉字模式，flag:1设置汉字模式，flag:0取消汉字模式
 */
void
setPrinterZhMode(UINT8 flag)
{
    priterBuffer[0] = 0x1c;

    if (0 == flag) {
        priterBuffer[0] = 0x2e;
    } else {
        priterBuffer[0] = 0x26;
    }

    UART_SendData(PRINTER_PORT, priterBuffer, 2, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印机对齐模式
 */
void
setPrinterAlignMode(UINT8 mode)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x61;
    priterBuffer[2] = mode;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印机行间距
 */
void
setPrinterLineSpace(UINT8 space)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x33;
    priterBuffer[2] = space;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置字符右边距
 */
void
setPrinterChRightSpace(UINT8 space)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x20;
    priterBuffer[2] = space;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印左边距，单位为mm，不能超出可打印范围
 */
void
setPrinterLeftSpace(UINT16 mm)
{
    mm >>= 3;

    priterBuffer[0] = 0x1d;
    priterBuffer[1] = 0x4c;
    priterBuffer[2] = (UINT8)mm;
    priterBuffer[3] = (UINT8)(mm >> 8);

    UART_SendData(PRINTER_PORT, priterBuffer, 4, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印区域宽度，单位为mm，不能超出可打印范围
 */
void
setPrinterRange(UINT16 mm)
{
    mm >>= 3;

    priterBuffer[0] = 0x1d;
    priterBuffer[1] = 0x57;
    priterBuffer[2] = (UINT8)mm;
    priterBuffer[3] = (UINT8)(mm >> 8);

    UART_SendData(PRINTER_PORT, priterBuffer, 4, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印时的倍高和倍宽
 */
void
setPrinterSize(UINT8 h, UINT8 w)
{
    UINT8 size;

    if (h > PRINTER_MAX_SIZE_H) {
        h = PRINTER_DEFALUT_SIZE_H;
    }

    if (w > PRINTER_MAX_SIZE_W) {
        w = PRINTER_DEFALUT_SIZE_W;
    }

    size = h + (w << 4);

    priterBuffer[0] = 0x1d;
    priterBuffer[1] = 0x21;
    priterBuffer[2] = size;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置打印灰度
 */
void
setPrinterGrayLevel(UINT8 level)
{
    if (level > PRINTER_MAX_GRAY_LV) {
        level = PRINTER_DEFAULT_GRAY_LV;
    }

    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x6d;
    priterBuffer[2] = level;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置或取消反白打印
 */
void
setPrinterAntiWhite(UINT8 flag)
{
    priterBuffer[0] = 0x1d;
    priterBuffer[1] = 0x42;

    if (0 == flag) {
        priterBuffer[2] = 0;
    } else {
        priterBuffer[2] = 1;
    }

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置或取消颠倒打印
 */
void
setPrinterReverse(UINT8 flag)
{
    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x7b;

    if (0 == flag) {
        priterBuffer[2] = 0;
    } else {
        priterBuffer[2] = 1;
    }

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：设置或取消打印下划线
 */
void
setPrinterUnderLine(UINT8 underline)
{
    if (underline > PRINTER_UNDER_LINE_2P) {
        underline = PRINTER_CANCEL_UNDER_LINE;
    }

    priterBuffer[0] = 0x1b;
    priterBuffer[1] = 0x2d;
    priterBuffer[2] = underline;

    UART_SendData(PRINTER_PORT, priterBuffer, 3, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：向打印机发送打印内容
 */
void
writePrinterBuffer(const char *str)
{
    UART_SendData(PRINTER_PORT, (const uint8_t *)str, strlen(str), _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：打印并换行
 */
void
printerLF(void)
{
    priterBuffer[0] = 0x0a;
    UART_SendData(PRINTER_PORT, priterBuffer, 1, _MODE_BLOCK);
}

/*
 * 参数：
 * 返回：
 * 说明：打印并回车
 */
void
printerCR(void)
{
    priterBuffer[0] = 0x0d;
    UART_SendData(PRINTER_PORT, priterBuffer, 1, _MODE_BLOCK);
}

// end of file
