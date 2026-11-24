#include <ti/devices/msp/msp.h>
#include "../inc/SPI.h"
#include "../inc/Clock.h"
#include "../inc/Timer.h"
#include "../inc/LaunchPad.h"

// This is the 5 in screen driver code for the RA8875 Chip

// This is using SPI0

// Below is likely pins for BOARDCHIP not LAUNCHPAD
#define SDO_PIN 13 // also POCI (PA4)
#define SDI_PIN 12 // also PICO (PA5)
#define CS_PIN 9 // PA2
#define SCLK_PIN 13 // PA6

void SPI0_Init(){
      // assumes GPIOA and GPIOB are reset and powered previously
  SPI0->GPRCM.RSTCTL = 0xB1000003;
  SPI0->GPRCM.PWREN = 0x26000001;
  // Configure pins for SPI0
  IOMUX->SECCFG.PINCM[PB18INDEX] = 0x00000083;  // SPI0 SCLK 8
  IOMUX->SECCFG.PINCM[PA8INDEX]  = 0x00000083;  // SPI0 CS0 5
  IOMUX->SECCFG.PINCM[PB17INDEX] = 0x00000083;  // SPI0 PICO 7
  IOMUX->SECCFG.PINCM[PA13INDEX] = 0x00040083;  // SPI0 POCI 6
  Clock_Delay(24); // time for gpio to power up
  SPI0->CLKSEL = 8; // SYSCLK
  SPI0->CLKDIV = 0; // divide by 1
// SCR is in bits 2-0 (0 to 7), divide by SCR+1
  SPI0->CLKCTL = 99; // 8 MHz = 80MHz/((4 + 1) * 2)
  SPI0->CTL0 = 0x032F;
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

void SPI0_Out(uint16_t data){
  SPI0_OutIn(data);
}


void LCD_CmdWrite(uint16_t cmd)
{	
	SPI0_Out(0x8000 | (cmd & 0xFF));
}

void LCD_DataWrite(uint16_t data)
{
	SPI0_Out(0x0000 | (data & 0xFF));
}

uint16_t LCD_DataRead(void)
{
    return SPI0_OutIn(0x4000);
}

uint16_t LCD_StatusRead(void)
{
    return SPI0_OutIn(0xC000);
}

void Write_Dir(uint16_t cmd, uint16_t data)
{
  LCD_CmdWrite(cmd);
  LCD_DataWrite(data);
}

void PLL_ini(void)
{
    LCD_CmdWrite(0x88);      
    LCD_DataWrite(0x0a);
    Clock_Delay1ms(1);     
    LCD_CmdWrite(0x89);        
    LCD_DataWrite(0x02);  
    Clock_Delay1ms(1);    
}

void LCD_Initial(void)
{ 	
    PLL_ini();
	LCD_CmdWrite(0x10);	 //SYSR   bit[4:3]=00 256 color  bit[2:1]=  00 8bit MPU interface
	LCD_DataWrite(0x0C);   //                 1x 64k color             1x	16bit 						 
	
	LCD_CmdWrite(0x04);    //PCLK
	LCD_DataWrite(0x82);   //
	Clock_Delay1ms(1);    

	//Horizontal set
	LCD_CmdWrite(0x14);	 //HDWR//Horizontal Display Width Setting Bit[6:0]  
	LCD_DataWrite(0x3b); //Horizontal display width(pixels) = (HDWR + 1)*8       0x27
	LCD_CmdWrite(0x15);	 //HNDFCR//Horizontal Non-Display Period fine tune Bit[3:0] 
	LCD_DataWrite(0x02); //(HNDR + 1)*8 +HNDFCR
	LCD_CmdWrite(0x16);	 //HNDR//Horizontal Non-Display Period Bit[4:0] 
	LCD_DataWrite(0x03); //Horizontal Non-Display Period (pixels) = (HNDR + 1)*8 
	LCD_CmdWrite(0x17);	 //HSTR//HSYNC Start Position[4:0] 
	LCD_DataWrite(0x01); //HSYNC Start Position(PCLK) = (HSTR + 1)*8 
	LCD_CmdWrite(0x18);	 //HPWR//HSYNC Polarity ,The period width of HSYNC. 
	LCD_DataWrite(0x03); //HSYNC Width [4:0]   HSYNC Pulse width(PCLK) = (HPWR + 1)*8 

	//Vertical set
	LCD_CmdWrite(0x19); //VDHR0 //Vertical Display Height Bit [7:0] 
	LCD_DataWrite(0x0f); //Vertical pixels = VDHR + 1	0xef
	LCD_CmdWrite(0x1a); //VDHR1 //Vertical Display Height Bit [8] 
	LCD_DataWrite(0x01); //Vertical pixels = VDHR + 1 	0x00
	LCD_CmdWrite(0x1b); //VNDR0 //Vertical Non-Display Period Bit [7:0]
	LCD_DataWrite(0x0F); //Vertical Non-Display area = (VNDR + 1) 
	LCD_CmdWrite(0x1c); //VNDR1 //Vertical Non-Display Period Bit [8] 
	LCD_DataWrite(0x00); //Vertical Non-Display area = (VNDR + 1) 
	LCD_CmdWrite(0x1d); //VSTR0 //VSYNC Start Position[7:0]
	LCD_DataWrite(0x0e); //VSYNC Start Position(PCLK) = (VSTR + 1) 
	LCD_CmdWrite(0x1e); //VSTR1 //VSYNC Start Position[8] 
	LCD_DataWrite(0x06); //VSYNC Start Position(PCLK) = (VSTR + 1) 
	LCD_CmdWrite(0x1f);	 //VPWR //VSYNC Polarity ,VSYNC Pulse Width[6:0]
	LCD_DataWrite(0x01); //VSYNC Pulse Width(PCLK) = (VPWR + 1) 

	LCD_CmdWrite(0x8a);//PWM setting
	LCD_DataWrite(0x80);
	LCD_CmdWrite(0x8a);//PWM setting
	LCD_DataWrite(0x81);//open PWM
	LCD_CmdWrite(0x8b);//Backlight brightness setting
	LCD_DataWrite(0xff);//Brightness parameter 0xff-0x00
}

void screenDriverInit(){
    SPI0_Init();
    Clock_Delay1ms(100);    
    LCD_Initial();
    Write_Dir(0x01,0x80); // Display on
    
}