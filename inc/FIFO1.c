// FIFO1.c
// Runs on any microcontroller
// Provide functions that implement the Software FiFo Buffer
// Last Modified: April 6, 2025
// Student names: Krish Dalela, Lucas Schleizer
#include <stdint.h>


// Declare state variables for FiFo
//        size, buffer, put and get indexes
#define FIFO_SIZE 16
uint8_t putIndex, getIndex;
uint8_t queue[FIFO_SIZE];
// *********** Fifo1_Init**********
// Initializes a software FIFO1 of a
// fixed size and sets up indexes for
// put and get operations
void Fifo1_Init(){
//Complete this
  putIndex = 0;
  getIndex = 0;
}

// *********** Fifo1_Put**********
// Adds an element to the FIFO1
// Input: data is character to be inserted
// Output: 1 for success, data properly saved
//         0 for failure, FIFO1 is full
uint32_t Fifo1_Put(char data){
  //Complete this routine
  if((putIndex+1)%FIFO_SIZE == getIndex) return 0;
  queue[putIndex] = data;
  putIndex = (putIndex+1)%FIFO_SIZE;
  return 1;
}

// *********** Fifo1_Get**********
// Gets an element from the FIFO1
// Input: none
// Output: If the FIFO1 is empty return 0
//         If the FIFO1 has data, remove it, and return it
char Fifo1_Get(void){
  //Complete this routine
  if(getIndex == putIndex) return 0;
  char data = queue[getIndex];
  getIndex = (getIndex+1)%FIFO_SIZE;
  return data; // replace this line with your solution
}



