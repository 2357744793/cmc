#include "debugging.h"

#include "uart_.h"

void
UART_SendData(M0P_UART_TypeDef *port, const uint8_t *buff, int len, int mode)
{
    int i;
    for (i = 0; i < len; ++i) {
        Uart_SendDataPoll(port, buff[i]);
    }
}
