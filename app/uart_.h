#ifndef UART__H
#define UART__H

#include "uart.h"

#define _MODE_BLOCK 0

#define PRINTER_PORT M0P_UART0
#define SCREEN_UART_PORT M0P_UART1

void
UART_SendData(M0P_UART_TypeDef *port, const uint8_t *buff, int len, int mode);

#endif
