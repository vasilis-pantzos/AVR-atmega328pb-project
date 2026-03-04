#include <stdio.h>

#include "twi.h"
#include "PCA9555.h"

#define TWI_READ 1 // reading from twi device
#define TWI_WRITE 0 // writing to twi device
#define PCA9555_0_ADDRESS 0x40 //A0=A1=A2=0 by hardware

void PCA9555_0_write(PCA9555_REGISTERS reg, uint8_t value)
{
    twi_start_wait(PCA9555_0_ADDRESS + TWI_WRITE);
    twi_write(reg);
    twi_write(value);
    twi_stop();
}

uint8_t PCA9555_0_read(PCA9555_REGISTERS reg)
{
    uint8_t ret_val;
    twi_start_wait(PCA9555_0_ADDRESS + TWI_WRITE);
    twi_write(reg);
    twi_rep_start(PCA9555_0_ADDRESS + TWI_READ);
    ret_val = twi_readNak();
    twi_stop();
    return ret_val;
}