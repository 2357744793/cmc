/*
 * 文件名称：UartPrinter.h
 * 最后修改：
 * 功能说明：串口打印机操作模块
 */
#ifndef UART_PRINTER_H
#define UART_PRINTER_H

#include "datatype.h"

// 打印机模式
#define PRINTER_FONT12X24 ((UINT8)0x0)
#define PRINTER_FONT8X16 ((UINT8)0x01)
#define PRINTER_HX2 ((UINT8)0x10)
#define PRINTER_WX2 ((UINT8)0x20)
#define PRINTER_UNDERLINE ((UINT8)0x80)

// 打印对齐方式
#define PRINTER_LEFG_ALIGN ((UINT8)0x0)
#define PRINTER_CENTER_ALIGN ((UINT8)0x01)
#define PRINTER_RIGHT_ALIGN ((UINT8)0x02)

// 默认行间距
#define PRINTER_DEFAULT_LINE_SPACE ((UINT8)3)

// 字符大小（倍高和倍宽）
#define PRINTER_SIZE_H_X1 ((UINT8)0)
#define PRINTER_SIZE_H_X2 ((UINT8)1)
#define PRINTER_SIZE_H_X3 ((UINT8)2)
#define PRINTER_SIZE_H_X4 ((UINT8)3)
#define PRINTER_SIZE_H_X5 ((UINT8)4)
#define PRINTER_SIZE_H_X6 ((UINT8)5)
#define PRINTER_SIZE_H_X7 ((UINT8)6)
#define PRINTER_SIZE_H_X8 ((UINT8)7)
#define PRINTER_MAX_SIZE_H ((UINT8)7)
#define PRINTER_DEFALUT_SIZE_H ((UINT8)0)

#define PRINTER_SIZE_W_X1 ((UINT8)0)
#define PRINTER_SIZE_W_X2 ((UINT8)1)
#define PRINTER_SIZE_W_X3 ((UINT8)2)
#define PRINTER_SIZE_W_X4 ((UINT8)3)
#define PRINTER_SIZE_W_X5 ((UINT8)4)
#define PRINTER_SIZE_W_X6 ((UINT8)5)
#define PRINTER_SIZE_W_X7 ((UINT8)6)
#define PRINTER_SIZE_W_X8 ((UINT8)7)
#define PRINTER_MAX_SIZE_W ((UINT8)7)
#define PRINTER_DEFALUT_SIZE_W ((UINT8)0)

// 打印灰度设置
#define PRINTER_GRAY_LV_0 ((UINT8)0)
#define PRINTER_GRAY_LV_1 ((UINT8)1)
#define PRINTER_GRAY_LV_2 ((UINT8)2)
#define PRINTER_GRAY_LV_3 ((UINT8)3)
#define PRINTER_GRAY_LV_4 ((UINT8)4)
#define PRINTER_GRAY_LV_5 ((UINT8)5)
#define PRINTER_GRAY_LV_6 ((UINT8)6)
#define PRINTER_GRAY_LV_7 ((UINT8)7)
#define PRINTER_GRAY_LV_8 ((UINT8)8)
#define PRINTER_GRAY_LV_9 ((UINT8)9)
#define PRINTER_GRAY_LV_10 ((UINT8)10)
#define PRINTER_GRAY_LV_11 ((UINT8)11)
#define PRINTER_GRAY_LV_12 ((UINT8)12)
#define PRINTER_DEFAULT_GRAY_LV ((UINT8)7)
#define PRINTER_MAX_GRAY_LV ((UINT8)12)

// 打印下划线设置
#define PRINTER_CANCEL_UNDER_LINE ((UINT8)0)
#define PRINTER_UNDER_LINE_1P ((UINT8)1)
#define PRINTER_UNDER_LINE_2P ((UINT8)2)

void initPrinter(void);

void resetPrinter(void);
void setPrinterMode(UINT8 mode);
void setPrinterFont(UINT8 font);
void setPrinterZhMode(UINT8 flag);
void setPrinterAlignMode(UINT8 mode);
void setPrinterLineSpace(UINT8 space);
void setPrinterChRightSpace(UINT8 space);
void setPrinterRange(UINT16 mm);
void setPrinterSize(UINT8 h, UINT8 w);
void setPrinterGrayLevel(UINT8 level);
void setPrinterAntiWhite(UINT8 flag);
void setPrinterReverse(UINT8 flag);
void setPrinterUnderLine(UINT8 underline);
void writePrinterBuffer(const char *str);
void printerLF(void);
void printerCR(void);

#endif
