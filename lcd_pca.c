
#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>

#include "PCA9555.h"

void write_2_nibbles(char x){
    char temp = x;
    char y = PCA9555_0_read(REG_INPUT_0);

    y &= 0x0F;
    x &= 0xF0;
    x += y;

    PCA9555_0_write(REG_OUTPUT_0, x);
    char z = PCA9555_0_read(REG_INPUT_0);
    PCA9555_0_write(REG_OUTPUT_0, (z|0x08));
    PCA9555_0_write(REG_OUTPUT_0, (z&0xF7));
    x = temp;
    x = (x & 0x0F) << 4 | (x & 0xF0) >> 4; //swap nibbles
    x &= 0xF0;
    x += y;

    PCA9555_0_write(REG_OUTPUT_0, x);
    z = PCA9555_0_read(REG_INPUT_0);
    PCA9555_0_write(REG_OUTPUT_0, (z|0x08));
    PCA9555_0_write(REG_OUTPUT_0, (z&0xF7));
    return;
}

void lcd_data(char x){
    char z = PCA9555_0_read(REG_INPUT_0);
    PCA9555_0_write(REG_OUTPUT_0, (z|0x04));
    write_2_nibbles(x);
    _delay_us(43);
    return;
}

void lcd_string(char *x){
    int i = 0;
    while (x[i] != '\0') lcd_data(x[i++]);
    return;
}


void lcd_clear_display()
{
    uint8_t clear_disp = 0x01;  // Clear display command
    lcd_command(clear_disp);    
    _delay_ms(5);               // Wait 5 msec
    return;
}

void lcd_command(char x){
    char z = PCA9555_0_read(REG_INPUT_0);
    PCA9555_0_write(REG_OUTPUT_0, (z&0xFB));
    write_2_nibbles(x);
    _delay_us(39);
    return;
}

void lcd_init(){
    _delay_ms(40);

    PCA9555_0_write(REG_CONFIGURATION_0, 0x00);

    PCA9555_0_write(REG_OUTPUT_0, 0x30);
    char z = PCA9555_0_read(REG_INPUT_0);
    PCA9555_0_write(REG_OUTPUT_0, (z|0x08));
    PCA9555_0_write(REG_OUTPUT_0, (z&0xF7));
    _delay_us(39);

    PCA9555_0_write(REG_OUTPUT_0, 0x30);
    z = PCA9555_0_read(REG_INPUT_0);
    PCA9555_0_write(REG_OUTPUT_0, (z|0x08));
    PCA9555_0_write(REG_OUTPUT_0, (z&0xF7));
    _delay_us(39);

    PCA9555_0_write(REG_OUTPUT_0, 0x20);
    z = PCA9555_0_read(REG_INPUT_0);
    PCA9555_0_write(REG_OUTPUT_0, (z|0x08));
    PCA9555_0_write(REG_OUTPUT_0, (z&0xF7));
    _delay_us(39);

    lcd_command(0x28);
    lcd_command(0x0c);
    lcd_command(0x01);
    _delay_us(1530);
    lcd_command(0x06);
    return;
}


void lcd_print(const char *s) {
    while (*s) {          // ??? ? ?????????? ??? ????? ? ?????????? (null terminator '\0')
        lcd_data(*s);     // ?????? ??? ???????? ????????? ???? ?????
        s++;              // ??????? ???? ??????? ?????????
    }
}