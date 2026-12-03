#include <ti/devices/msp/msp.h>
#include "../inc/Clock.h"
#include "ScreenDriver.h"
#include "SPI.h"

void SPI0_Init(){
      // assumes GPIOA and GPIOB are reset and powered previously
  SPI0->GPRCM.RSTCTL = 0xB1000003;
  SPI0->GPRCM.PWREN = 0x26000001;
  // Configure pins for SPI0
  /*
  IOMUX->SECCFG.PINCM[PB18INDEX] = 0x00000083;  // SPI0 SCLK 8
  IOMUX->SECCFG.PINCM[PA8INDEX]  = 0x00000083;  // SPI0 CS0 5
  IOMUX->SECCFG.PINCM[PB17INDEX] = 0x00000083;  // SPI0 PICO 7 MOSI
  */
  //IOMUX->SECCFG.PINCM[PA13IDNEX] = 0x00040083;  // SPI0 POCI 6 MISO

  IOMUX->SECCFG.PINCM[SCREENSCLK_PIN] = 0x00000083;  // SPI0 SCLK 8
  IOMUX->SECCFG.PINCM[SCREENCS_PIN]  = 0x00000083;  // SPI0 CS0 5
  IOMUX->SECCFG.PINCM[SDI_PIN] = 0x00000083;  // SPI0 PICO 7 MOSI
  IOMUX->SECCFG.PINCM[SDO_PIN] = 0x00040083;  // SPI0 POCI 6 MISO
  Clock_Delay(24); // time for gpio to power up
  SPI0->CLKSEL = 8; // SYSCLK
  SPI0->CLKDIV = 0; // divide by 1
// SCR is in bits 2-0 (0 to 7), divide by SCR+1
  SPI0->CLKCTL = 15; // 1 MHz = 32MHz/((15 + 1) * 2), slow until the RA8875 PLL is set
// Before LCD_Initial() sets its PLL the RA8875 runs at 20 MHz, so it only takes writes up to
// 20/3 = 6.7 MHz and reads up to 20/6 = 3.3 MHz. screenDriverInit() calls SPI0_SetFast()
// once the PLL is running (55 MHz: writes up to 18 MHz, reads up to 9 MHz).
  SPI0->CTL0 = 0x002F;
// bit 14 CSCLR=0 not cleared
// bits 13-12 CSSEL=0 CS0
// bit 9 SPH = 0
// bit 8 SPO = 0
// bits 6-5 FRF = 01 (4 wire)
// bits 4-0 n=15, data size is n+1 (16-bit data)
  SPI0->CTL1 = 0x0015;
// bits 29-24 RXTIMEOUT=0
// bits 23-16 REPEATX=0 disabled
// bits 15-12 CDMODE=0 manual
// bit 11 CDENABLE=0 CS3
// bit 7-5 =0 no parity
// bit 4=1 MSB first
// bit 3=0 POD (not used, not peripheral)
// bit 2=1 CP controller mode
// bit 1=0 LBM disable loop back
// bit 0=1 enable SPI
}

// This sends 16-bit words

uint16_t SPI0_OutIn(uint16_t data){
  while((SPI0->STAT&0x02) == 0x00){}; // spin if TxFifo full
  SPI0->TXDATA = data;
  while((SPI0->STAT&0x04) == 0x04){};
  return SPI0->RXDATA & 0xFF;
}

// 8 MHz = 32MHz/((1 + 1) * 2). Only after LCD_Initial() has set the RA8875's PLL.
void SPI0_SetFast(void){
  while(SPI0->STAT & 0x10){};   // let the last frame finish (bit 4 = busy)
  SPI0->CTL1 &= ~0x01u;         // disable while changing the bit rate
  SPI0->CLKCTL = 1;
  SPI0->CTL1 |= 0x01u;          // enable
}
