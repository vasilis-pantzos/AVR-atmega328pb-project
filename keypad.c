#define F_CPU 16000000UL
#include <stdio.h>
#include <util/delay.h>

#include "twi.h"
#include "PCA9555.h"

int scan_row(int row){
    uint8_t val[4] = {0xFE, 0xFD, 0xFB, 0xF7};
    PCA9555_0_write(REG_OUTPUT_1, val[row]); //scan row of the specified value from keypad

    uint8_t x = ~PCA9555_0_read(REG_INPUT_1) & 0xF0; //input state of collumn (IO1_4 to IO1_7)
    if (x == 0x10) return 1; // ??????? ????? ????? 4 ,3, 2, 1
    if (x == 0x20) return 2;
    if (x == 0x40) return 3;
    if (x == 0x80) return 4;
    return 0;
}

int scan_keypad(){
    int i = scan_row(0);
    if (i != 0) return i; // buttons 1-4
    i = scan_row(1);
    if(i != 0) return 4+i; //offset 4 to get buttons 5-8
    i = scan_row(2);
    if(i != 0) return 8+i; //offset to get buttons 9-12
    i = scan_row(3);
    if(i != 0) return 12+i; //offset to get button 12-15
    return 0;
}

//...RISING EDGE... Enabled when key released
int scan_keypad_rising_edge(int *keypad_state){
    int pressed_key, old_state;
    if ((pressed_key = scan_keypad()) != (old_state = *keypad_state)){ //check if the button pressed is the same as before
        old_state = pressed_key;
       // while (old_state == (pressed_key = scan_keypad())) //blocking while until button is stopped pressed 
            _delay_ms(20);
        *keypad_state = pressed_key;
    }
    return old_state; 
}

char keypad_to_ascii(int *keypad_state){
    char keys[16] = {'*', '0', '#', 'D', '7', '8', '9', 'C', '4', '5', '6', 'B', '1', '2', '3', 'A'}; //ascii characters to be retrieved

    int key = scan_keypad_rising_edge(keypad_state);
    if (key != 0) return keys[key-1];  //transform index from 1-16 to 0-15
    return 0;
}
