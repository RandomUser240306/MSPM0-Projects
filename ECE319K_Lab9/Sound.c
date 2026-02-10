// Sound.c
// Runs on MSPM0
// Sound assets in sounds/sounds.h
// your name
// your data 
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "Sound.h"
#include "sounds/sounds.h"
#include "../inc/DAC.h"
#include "../inc/Timer.h"


void SysTick_IntArm(uint32_t period, uint32_t priority){
  // write this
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
// initialize a 8kHz SysTick, however no sound should be started
// initialize any global variables
// Initialize the 5-bit DAC
void Sound_Init(void){
// write this
  DAC_Init();
}
const uint8_t *audioPtr;
uint32_t audioIndex, audioStop;
void SysTick_Handler(void){ // called at 8 kHz
  // output one value to DAC if a sound is active
    // output one value to DAC if a sound is active
  DAC_Out(audioPtr[audioIndex]<<4);
  audioIndex++;
  if(audioIndex==audioStop) SysTick_Disable();
}

//******* Sound_Start ************
// This function does not output to the DAC. 
// Rather, it sets a pointer and counter, and then enables the SysTick interrupt.
// It starts the sound, and the SysTick ISR does the output
// feel free to change the parameters
// Sound should play once and stop
// Input: pt is a pointer to an array of DAC outputs
//        count is the length of the array
// Output: none
// special cases: as you wish to implement
void Sound_Start(const uint8_t *pt, uint32_t count){
// write this
  audioPtr = pt;
  audioIndex = 0;
  audioStop = count;
  SysTick_IntArm(10000,0);
}
void Sound_Shoot(void){
// write this
  Sound_Start( shoot, 4080);
}
void Sound_Killed(void){
// write this

}
void Sound_Explosion(void){
// write this

}

void Sound_Fastinvader1(void){

}
void Sound_Fastinvader2(void){

}
void Sound_Fastinvader3(void){

}
void Sound_Fastinvader4(void){

}
void Sound_Highpitch(void){
  Sound_Start(highpitch, 1802);
}
void Sound_Walk(void){
  Sound_Start(walking, 3253);
}
void Sound_Hit(void) {
  Sound_Start(metal_crunch, 3525);
}
