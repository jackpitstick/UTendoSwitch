#ifndef SPI_H
#define SPI_H
#include <stdint.h>

void SPI0_Init(void);              // SPI0 to the RA8875 at 1 MHz
void SPI0_SetFast(void);           // 8 MHz, after the RA8875's PLL is set
uint16_t SPI0_OutIn(uint16_t data);

#endif
