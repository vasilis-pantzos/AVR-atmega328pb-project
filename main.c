#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "twi.h"
#include "PCA9555.h"
#include "lcd_pca.h"
#include "one_wire.h"
#include "usart.h"
#include "keypad.h"
#include "adc.h"

//for using the nurse call inside the while loop 
void wait_and_check_keypad(uint16_t wait_ms, bool *trigger_nurse) 
{
    uint16_t elapsed = 0;
    while (elapsed < wait_ms) 
    {
        int key = 0;
        char k = keypad_to_ascii(&key);
        if (k == '3') *trigger_nurse = true;
        _delay_ms(10);
        elapsed += 10;
    }
}

int main()
{
    // --- 1. INITIALIZATION ---
    twi_init();
    
    PCA9555_0_write(REG_CONFIGURATION_0, 0x00); // Port 0: All Output (for LCD/LEDs)
    PCA9555_0_write(REG_CONFIGURATION_1, 0xF0);
    usart_init(103); 
    lcd_init();
    PWM_init(); 
    ADC_init();
    //lcd_clear_display();
    lcd_command(0x02);
    
    char buffer[150];
    char receive[100];
    bool nurse_call = false;
    char status[20];

    // --- RESTART ESP ---
    usart_print("ESP:restart\n");
    lcd_print("Restarting...");
    _delay_ms(3000); 
   // lcd_clear_display();
    lcd_command(0x02);

    // --- STEP 1: CONNECT ---
    while(1)
    {
        usart_print("ESP:connect\n");
        
        bool found = false;
        // Check 3 times for response
        for(int i=0; i<3; i++) {
            memset(receive, 0, sizeof(receive));
            usart_receive_string(receive, 99);
            
            _delay_ms(2000);
            
            if (strstr(receive, "Success")) {
                found = true;
                break;
            }
        }

        if (found) {
            lcd_print("1.Success      ");
            _delay_ms(2000);
            //lcd_clear_display();
            lcd_command(0x02);
            break;
        }
        else {
            lcd_print("1.Waiting...");
            _delay_ms(2000);
            //lcd_clear_display();
            lcd_command(0x02);
        }
    }

    
    // Give ESP time to stabilize after connection before sending URL
    _delay_ms(1000); 

    // --- STEP 2: URL ---
    while(1)
    {
        // Debug Print: Tell user we are trying Step 2
        lcd_print("2.Setting URL");
        
       
        usart_print("ESP:url:\"http://192.168.1.250:5000/data\"\n");
        
        bool found = false;
        for(int i=0; i<3; i++) {
            memset(receive, 0, sizeof(receive));
            usart_receive_string(receive, 99);
            if (strstr(receive, "Success")) {
                found = true;
                break;
            }
        }
        
        //lcd_clear_display();
        lcd_command(0x02);// Clear the "Setting URL" text

        if (found) {
            lcd_print("2.Success       ");
            _delay_ms(2000);
            //lcd_clear_display();
            lcd_command(0x02);
            break;
        }
        else {
            lcd_print("2.Fail");
            _delay_ms(2000);
            //lcd_clear_display();
            lcd_command(0x02);
        }
    }

    lcd_print("System Active"); 
    _delay_ms(2000); 

    // --- 3. MAIN LOOP ---
    while(1)
    {
        lcd_clear_display();
        lcd_command(0x02);
        
        uint16_t temperature = temp();
        
        lcd_command(0x02);
        float temp_celsius = 0.0;

        if (temperature == 0x8000) {lcd_print("No Device"); _delay_ms(2000);}
        else {    
            if (temperature & 0x8000) temperature = (~temperature) + 1; 
            temp_celsius = (temperature >> 4) + (temperature & 0x0F) * 0.0625;
            temp_celsius += 12.0; 
        }
        
        wait_and_check_keypad(4000, &nurse_call);

        uint16_t ADC_value = ADC_conversion(); 
        _delay_ms(50); 
        float pressure = (ADC_value * 20.0) / 1023.0;

        PCA9555_0_write(REG_OUTPUT_0, 0x00);
        PCA9555_0_write(REG_OUTPUT_1, 0x00);

        // CHECK KEYPAD
        int keypad = 0;
        if (keypad_to_ascii(&keypad) == '3') nurse_call = true;
        

        
    if(nurse_call) 
    {
        lcd_clear_display();
        lcd_print("NURSE CALL!");
        lcd_command(0xC0); 
        lcd_print("Press # to Stop");

        // We wait 4 seconds 
        for(int i = 0; i < 400; i++) 
        {
            int key_val = 0;
            char k = keypad_to_ascii(&key_val);
        
            // If '#' is pressed, cancel
            if (k == '#') 
            {
                nurse_call = false;
                strcpy(status, "OK");
            
           
                lcd_clear_display();
                lcd_print("CANCELLED");
                _delay_ms(1000); 
                break; 
            }
        
            _delay_ms(10); 
        }

    // If after the loop nurse_call is still true, set status
        if(nurse_call) strcpy(status, "NURSE CALL");
    } 
        else {
            if (pressure > 12.0 || pressure < 4.0) strcpy(status, "CHECK PRESSURE");
            else if (temp_celsius < 34.0 || temp_celsius > 37.0) strcpy(status, "CHECK TEMP");
            else strcpy(status, "OK");
        }

        // DISPLAY
        int t_int = (int)temp_celsius;
        int t_dec = (int)((temp_celsius - t_int) * 10);
        int p_int = (int)pressure;
        int p_dec = (int)((pressure - p_int) * 10);

        sprintf(buffer, "T:%d.%d P:%d.%d", t_int, t_dec, p_int, p_dec);
        lcd_command(0x80);
        lcd_print(buffer);
        lcd_command(0xC0);
        lcd_print(status);

        wait_and_check_keypad(4000, &nurse_call);

        // SEND PAYLOAD
        sprintf(buffer, "ESP:payload:[{\"name\": \"temperature\",\"value\": \"%d.%d\"},{\"name\": \"pressure\",\"value\": \"%d.%d\"},{\"name\": \"team\",\"value\": \"23\"},{\"name\": \"status\",\"value\": \"%s\"}]\n", 
                t_int, t_dec, p_int, p_dec, status);
        usart_print(buffer);
        
        // Check Payload Response
        bool payload_success = false;
        for(int k=0; k<3; k++) {
            memset(receive, 0, sizeof(receive));
            usart_receive_string(receive, 99);
            if(strstr(receive, "Success")) { payload_success = true; break; }
        }
        
        lcd_clear_display();
        lcd_command(0x02);
        if(payload_success) lcd_print("3.Success");
        else lcd_print("3.Fail");
        
        wait_and_check_keypad(2000, &nurse_call);

        // TRANSMIT
        usart_print("ESP:transmit\n");
        
        memset(receive, 0, sizeof(receive));
        usart_receive_string(receive, 99);
        if(strstr(receive, "ESP:transmit")) {
             memset(receive, 0, sizeof(receive));
             usart_receive_string(receive, 99);
        }

        lcd_clear_display();
        lcd_command(0x02);
        lcd_print("4. ");
        lcd_print(receive);
        
        wait_and_check_keypad(4000, &nurse_call);
        nurse_call=0;
    }
}