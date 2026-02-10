#include "ti/devices/msp/peripherals/hw_gpio.h"
#include <ti/devices/msp/msp.h>

class Button {
    private:
        GPIO_Regs* port;
        uint8_t pin;
    public:
        Button() {
            
        }
        Button(uint8_t index, GPIO_Regs* port, uint8_t pin) {
            IOMUX->SECCFG.PINCM[index] = 0x00040081;
            this->port = port;
            this->pin = pin;
        }
        operator uint32_t() const {
            return port->DIN31_0&(1<<pin);
        }
};