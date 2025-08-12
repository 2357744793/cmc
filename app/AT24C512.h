#ifndef AT24C512_H
#define AT24C512_H

#include <stdint.h>

#define AT24C512_PAGE_SIZE ((uint16_t)128)

uint16_t AT24C512_sequenceRead(uint16_t addr, uint16_t len, uint8_t *buff);
uint16_t AT24C512_pageWrite(uint16_t addr, uint16_t len, const uint8_t *buff);

#endif
