/* iPod
 * Krish Dalela
 * March 25, 2025
 * Derived from John Valvano's SDCFile (https://users.ece.utexas.edu/~valvano/)
 * Derived from spi_controller_multibyte_fifo_poll_LP_MSPM0G3507_nortos_ticlang
 *              spi_controller_command_data_control_LP_MSPM0G3507_nortos_ticlang
 *              spi_peripheral_register_format_LP_MSPM0G3507_nortos_ticlang
 */


#include <ti/devices/msp/msp.h>
#include "../inc/LaunchPad.h"
#include "../inc/Clock.h"
#include "../inc/SPI.h"
#include "ST7735_SDC.h"
#include <stdlib.h>
#include <stdio.h>
#include "cmsis_gcc.h"
#include "integer.h"
#include "string.h"
#include "diskio.h"
#include "ff.h"
#include "../inc/DAC.h"
#include "../inc/Timer.h"
#include "../inc/TExaS.h"

static FATFS g_sFatFs;
FIL Song;
DIR Directory;
FILINFO info;
FRESULT MountFresult;
FRESULT Fresult;
DRESULT Result;
DSTATUS InitStatus;
unsigned char buffer[1024];
#define MAXBLOCKS 100

#define BUFSIZE8 1024
uint8_t Buf[BUFSIZE8];
uint8_t Buf2[BUFSIZE8];
uint32_t Count8;
uint8_t *front8; // buffer being output to DAC
uint8_t *back8;  // buffer being loaded from SDC
int flag8; // 1 means need data into back
uint8_t blockSize;
uint32_t sampleRate;
uint16_t bitsPerSample;
UINT successfulreads, successfulwrites;

//initializes PA27 and PA25 as GPIO inputs
void Button_Init() {
  IOMUX->SECCFG.PINCM[PA27INDEX] = 0x00040081; // regular GPIO input
  IOMUX->SECCFG.PINCM[PA25INDEX] = 0x00040081; // regular GPIO input
}
//reads WAV header and places important information into global variables
void readWAV(FIL* song) {
  f_read(&Song, back8, 44, &successfulreads);
  //bytes 0-3: "RIFF"
  //bytes 4-7: file size (not needed here bc EOF check)
  //bytes 8-11: "WAVE"
  //bytes 12-15: "fmt "
  //bytes 16-19: chunk size
  //bytes 20-21: audio format (this thing can't do floats, please don't put fp WAVs)
  //bytes 22-23: number of channels (we use mono anyways)
  //bytes 24-27: sample rate
  sampleRate = (back8[27]<<24) + (back8[26]<<16) + (back8[25]<<8) + (back8[24]);
  //bytes 28-31: bytes to read per second
  //bytes 32-33: bytes per block
  blockSize = ((back8[33]<<8) + (back8[32]));
  //bytes 34-35: number of bits per sample
  bitsPerSample = (back8[35]<<8) + (back8[34]);
  //bytes 36-39: "data"
  //bytes 40-43: size of sample data
}
// Describe the error with text on the LCD and then stall.  If
// the error was caused by a mistake in configuring SPI1, then
// the LCD will probably not work.
void diskError(char *errtype, int32_t code, int32_t block){
  ST7735_FillScreen(ST7735_BLACK);
  ST7735_DrawString(0, 0, "Err: ", ST7735_Color565(255, 0, 0));
  ST7735_DrawString(5, 0, errtype, ST7735_Color565(255, 0, 0));
  ST7735_DrawString(0, 1, "Code:", ST7735_Color565(255, 0, 0));
  ST7735_SetCursor(6, 1);
  ST7735_SetTextColor(ST7735_Color565(255, 0, 0));
  ST7735_OutUDec(code);
  ST7735_DrawString(0, 2, "Block:", ST7735_Color565(255, 0, 0));
  ST7735_SetCursor(7, 2);
  ST7735_OutUDec(block);
  while(1){};
}
void SysTick_IntArm(uint32_t period, uint32_t priority){
  SysTick->CTRL  = 0x00;      // disable during initialization
  SysTick->LOAD  = period-1;  // set reload register
  //The ARM Cortex-M0+ only implements the most significant 2 bits of each 8-bit priority field (giving the 4 priority levels).
  SCB->SHP[1]    = (SCB->SHP[1]&(~0xC0000000))|priority<<30;    // set priority (bits 31,30)
  SysTick->VAL   = 0;         // clear count, cause reload
  SysTick->CTRL  = 0x07;      // Enable SysTick IRQ and SysTick Timer
}
void SysTick_Disable() {
  SysTick->CTRL = 0x00;
}
void SysTick_Handler(void){
  uint32_t data;
  if(bitsPerSample==8) {
    data = front8[Count8]<<4;
    Count8++;
  } else if(bitsPerSample==16) {
    data = (front8[Count8]>>4) + (front8[Count8+1]<<4) + (1<<11);
  } else if(bitsPerSample==24) {
    data = (front8[Count8+1]>>4) + (front8[Count8+2]<<4) + (1<<11);
  } else if(bitsPerSample==32) {
    data = (front8[Count8+2]>>4) + (front8[Count8+3]<<4) + (1<<11);
  }
  Count8+=blockSize;
  DAC_Out(data); // 8 to 12 bit
  if(Count8 == BUFSIZE8){
    Count8 = 0;
    uint8_t *pt = front8;
    front8 = back8;
    back8 = pt; // swap buffers
    flag8 = 1;  // need more data
  }
}
//reads root directory of SD and populates array with 8.3 filenames of all .bin files (bins containing sound data for song)
//user can select song with positive logic buttons on PA27 and PA25, and play/pause with PA18 switch (S2)
#define PLAY 1<<18
#define LEFT 1<<27
#define RIGHT 1<<25
int main(void){ 
  __disable_irq();
  Clock_Init80MHz(0);
  LaunchPad_Init();
  Button_Init();
  //  TExaS_Init(0,0,&TExaS_LaunchPadLogic);
  // TExaS_Init(ADC0,6,0); // PB20 connected to PA15
  front8 = Buf2; // buffer being output to DAC
  back8 = Buf;   // buffer being written to from SDC
  Count8 = 0;
  flag8 = 0; // 1 means need data into back
  DAC_Init(); // 12bit DAC on PA15
  __enable_irq();
  InitStatus = disk_initialize(0);  // initialize disk
  ST7735_InitR(INITR_REDTAB);   // SPI HiLetgo ST7735R
  ST7735_FillScreen(ST7735_BLACK);
  ST7735_SetCursor(0, 0);
  if(InitStatus) diskError("disk_initialize", InitStatus, 0);
  ST7735_SetCursor(0, 1);
  ST7735_OutString("Mounting\n");
  MountFresult = f_mount(&g_sFatFs, "", 0);
  if(MountFresult){
    ST7735_DrawString(0, 0, "f_mount error", ST7735_Color565(0, 0, 255));
    while(1){};
  }
  Fresult = f_opendir(&Directory, "");
  if(Fresult){
    ST7735_DrawString(0, 6, "directory open error", ST7735_Color565(255, 0, 0));
    while(1){};
  }
  char files[100][13];
  uint8_t filesEnd=0;
  do {
    Fresult = f_readdir(&Directory, &info);
    if(Fresult){
        ST7735_DrawString(0, 6, "directory read error", ST7735_Color565(255, 0, 0));
        while(1){};
    }
    //checking if file is .bin
    uint8_t strLength = 0;
    while(info.fname[strLength]!=0) strLength++;
    if((info.fname[strLength-3])=='W' && (info.fname[strLength-2])=='A' && (info.fname[strLength-1])=='V') {
      strcpy(files[filesEnd], info.fname);
      filesEnd++;
    }

  }while (*(info.fname));
  ST7735_OutString("Select a song: \n");
  ST7735_DrawString(0, 5, files[0], ST7735_Color565(255, 255, 255));
  int8_t songIndex = 0;
  uint32_t lastPlay = 0;
  uint32_t lastLeft = 0;
  uint32_t lastRight = 0;
  while(1){
    //inputs reading
    uint32_t play = (GPIOA->DIN31_0)&PLAY;
    uint32_t left = (GPIOA->DIN31_0)&LEFT;
    uint32_t right = (GPIOA->DIN31_0)&RIGHT;
    if(play>lastPlay) {//plays song
      SysTick_Disable();
      Fresult = f_open(&Song, files[songIndex], FA_READ);
      if(Fresult){
        ST7735_DrawString(0, 6, "open error", ST7735_Color565(255, 0, 0));
        while(1){};
      }
      successfulreads = 0;
      readWAV(&Song);
      ST7735_DrawString(0, 6, "Playing ", ST7735_Color565(0, 0, 255));
      ST7735_DrawString(9, 6, files[songIndex], ST7735_Color565(0, 0, 255));
      SysTick_IntArm(80000000/sampleRate,0); 
      flag8 = 1;
    }
    if(left>lastLeft) {
      songIndex--;
      if(songIndex<0) songIndex=filesEnd-1;
      ST7735_DrawString(0, 5, files[songIndex], ST7735_Color565(255, 255, 255));
    }
    if(right>lastRight) {
      songIndex++;
      if(songIndex>=filesEnd) songIndex=0;
      ST7735_DrawString(0, 5, files[songIndex], ST7735_Color565(255, 255, 255));
    }
    lastPlay = play;
    lastLeft = left;
    lastRight = right;
    if(flag8){ // 1 means need data
      flag8 = 0;
        // 1.5ms to 1.6ms to read 512 bytes (256 16-bit integers)
      Fresult = f_read(&Song, back8, BUFSIZE8, &successfulreads);
      GPIOB->DOUTCLR31_0 = RED; // clear PB26
      if(Fresult){
        ST7735_DrawString(0, 6, "read error", ST7735_Color565(255, 0, 0));
        while(1){};
      }
      if(f_eof(&Song)) {
        ST7735_DrawString(0, 6, "SONG COMPLETE!", ST7735_Color565(0, 255, 0));
        SysTick_Disable();
      }
    }
    Clock_Delay1ms(1);
  }
}

