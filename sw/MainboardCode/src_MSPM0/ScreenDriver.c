#include <ti/devices/msp/msp.h>
#include "../inc/Clock.h"
#include "ScreenDriver.h"



// This is the 5 in screen driver code for the RA8875 Chip

// This is using SPI0

volatile uint8_t lastStatus;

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
  SPI0->CLKCTL = 3; // 8 MHz = 80MHz/((4 + 1) * 2)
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

void SPI0_Out(uint16_t data){
  SPI0_OutIn(data);
}

void SPI0_Flush(void){
    while((SPI0->STAT & 0x04) == 0){ (void)SPI0->RXDATA; }   // 0x04 set = RX FIFO empty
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

uint8_t LCD_readReg(uint8_t reg){
    SPI0_Flush();
    LCD_CmdWrite(reg);                 
    return LCD_DataRead() & 0xFF;     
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

uint16_t Chk_Busy(void)
{
	uint32_t n = 0;
    do {
        lastStatus = LCD_StatusRead();
        if(!(lastStatus & 0x80)) return 0;
        Clock_Delay1ms(1);
    } while(++n < 200);
    return -1;	   
}

void Text_Background_Color1(uint16_t b_color)
{
	LCD_CmdWrite(0x60);//BGCR0
	LCD_DataWrite((uint16_t)(b_color>>11));
	
	LCD_CmdWrite(0x61);//BGCR0
	LCD_DataWrite((uint16_t)(b_color>>5));
	
	LCD_CmdWrite(0x62);//BGCR0
	LCD_DataWrite((uint16_t)(b_color));
} 


void Test(void)
{	///display red
	Text_Background_Color1(color_red);//Background color setting
	Write_Dir(0X8E,0X80);//Began to clear the screen (display window)
}

void Active_Window(uint16_t XL,uint16_t XR ,uint16_t YT ,uint16_t YB)
{
	uint16_t temp;
    //setting active window X
	temp=XL;   
    LCD_CmdWrite(0x30);//HSAW0
	LCD_DataWrite(temp);
	temp=XL>>8;   
    LCD_CmdWrite(0x31);//HSAW1	   
	LCD_DataWrite(temp);

	temp=XR;   
    LCD_CmdWrite(0x34);//HEAW0
	LCD_DataWrite(temp);
	temp=XR>>8;   
    LCD_CmdWrite(0x35);//HEAW1	   
	LCD_DataWrite(temp);

    //setting active window Y
	temp=YT;   
    LCD_CmdWrite(0x32);//VSAW0
	LCD_DataWrite(temp);
	temp=YT>>8;   
    LCD_CmdWrite(0x33);//VSAW1	   
	LCD_DataWrite(temp);

	temp=YB;   
    LCD_CmdWrite(0x36);//VEAW0
	LCD_DataWrite(temp);
	temp=YB>>8;   
    LCD_CmdWrite(0x37);//VEAW1	   
	LCD_DataWrite(temp);
}

void MemoryWrite_Position(uint16_t X,uint16_t Y)
{
	uint16_t temp;

	temp=X;   
    LCD_CmdWrite(0x46);
	LCD_DataWrite(temp);
	temp=X>>8;   
    LCD_CmdWrite(0x47);	   
	LCD_DataWrite(temp);

	temp=Y;   
    LCD_CmdWrite(0x48);
	LCD_DataWrite(temp);
	temp=Y>>8;   
    LCD_CmdWrite(0x49);	   
	LCD_DataWrite(temp);
}

void Draw_PixelImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *image){
    Active_Window(x, x+w-1, y, y+h-1);
    MemoryWrite_Position(x, y);
    LCD_CmdWrite(0x02);
    uint32_t area = w*h;
    for(uint32_t i = 0; i < area; i++){
        LCD_DataWrite(image[i] >> 8);
        LCD_DataWrite(image[i] & 0xFF);
    }
    Active_Window(0, 479, 0, 271);
}

void Draw_RLEImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *image){
    Write_Dir(0x40, 0x00);
    Active_Window(0, 479, 0, 271);
    for(uint16_t row = 0; row < h; row++){
        MemoryWrite_Position(x, y + row);
        LCD_CmdWrite(0x02);
        uint16_t xVal = 0;
        while(xVal < w){
            uint8_t n = *image++;
            uint8_t hi = *image++;
            uint8_t lo = *image++;
            if(n == 0){
                return;
            }
            for(uint8_t k = 0; k < n; k++){
                LCD_DataWrite(hi);
                LCD_DataWrite(lo);
            }
            xVal += n;
        }
    }
}

void LCD_Initial(void)
{ 	
    PLL_ini();
    Chk_Busy();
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
    Clock_Delay1ms(400);   

    uint32_t t = 0;           
    while((LCD_StatusRead() == 0xFF) && (t++ < 100)){ 
        Clock_Delay1ms(10); 
    }

    LCD_Initial();
    Active_Window(0, 479, 0, 271);
    Write_Dir(0x01, 0x80);   // display ON
    
    Text_Background_Color1(color_white);
    Write_Dir(0x8E, 0x80);           // clear to white (optional)    
}