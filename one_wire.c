#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include<avr/interrupt.h>
#include<stdbool.h>


//?????????? Boolean 
bool one_wire_reset()
{
	DDRD |= (1 << PD4);       //PD4 output     
	PORTD &= ~(1 << PD4);           
	_delay_us(480);         
	
	DDRD &= ~(1 << PD4);            
	PORTD &= ~(1 << PD4);           // Disable pull-up resistor
	_delay_us(100);         
	
	uint8_t input = PIND & (1 << PD4);   //???????? ?? PD4 ??? ????? 0 ?????????? true, ??????????? ??????? 
	_delay_us(380);         
	
	
	if (input == 0x10) {return false;} // ?? ?? PD4 ????? 1 ???? ??????? false 
	return true;                                
}


uint8_t one_wire_receive_bit()
{
	DDRD |= (1 << PD4);            //  PD4 ????? 
	PORTD &= ~(1 << PD4);           
	_delay_us(2);                      
	DDRD &= ~(1 << PD4);            
	PORTD &= ~(1 << PD4);          
	_delay_us(10);                     
	uint8_t bit_to_receive = (PIND & (1 << PD4)) ? 1 : 0;  //Sampling input
	_delay_us(49);                      // Delay 49 usec
	
	return bit_to_receive;
}

void one_wire_transmit_bit(uint8_t bit_to_transmit)
{
	DDRD |= (1 << PD4);            
	PORTD &= ~(1 << PD4);           
	_delay_us(2);                       
	PORTD = (PORTD & ~(1 << PD4)) | ((bit_to_transmit & 0x01) ? (1 << PD4) : 0); //?? bit_to_transmit= 1 ?????????? pd4=1 
	_delay_us(58);                      
	
	DDRD &= ~(1 << PD4);            
	PORTD &= ~(1 << PD4);           
	_delay_us(1);                       
}

uint8_t one_wire_receive_byte()
{
	uint8_t received_byte = 0x00;       // ????????? ??? 8 bit ?????? 
	for (uint8_t i = 0; i < 8; i++)
	{
		uint8_t received_bit = one_wire_receive_bit();
		received_byte |= (received_bit << i);             // Logical Shift left ????? ? DS18b20 ??????? ????? ?? LSB
		
	}
	return received_byte;
}

void one_wire_transmit_byte(uint8_t byte_to_transmit)
{
	for (uint8_t i = 0; i < 8; i++)
	{
		uint8_t send_bit = (byte_to_transmit >> i) & 0x01;
		one_wire_transmit_bit(send_bit);
	}
}


uint16_t temp()
{
    uint8_t lsb, msb;
    bool dev;

    // 1. Reset & Detect (Atomic)
    cli(); 
    dev = one_wire_reset();
    sei();

    if(!dev) return 0x8000; // No Device

    // 2. Start Conversion
    one_wire_transmit_byte(0xCC); // Skip ROM
    one_wire_transmit_byte(0x44); // Convert T
    
    // 3. Wait for conversion (750ms)
    // The sensor needs this time to calculate temperature
    _delay_ms(750); 

    // 4. Reset & Read Command (Atomic)
    cli();
    dev = one_wire_reset();
    sei();
    
    if(!dev) return 0x8000; // Device disconnected during wait

    one_wire_transmit_byte(0xCC); // Skip ROM
    one_wire_transmit_byte(0xBE); // Read Scratchpad

    // 5. CRITICAL: ATOMIC READ
    // We disable interrupts while reading the 2 bytes.
    // This prevents UART/Timers from ruining the microsecond delays.
    cli(); 
    lsb = one_wire_receive_byte();
    msb = one_wire_receive_byte();
    sei(); // Turn interrupts back on immediately

    // Combine bytes
    uint16_t result = lsb | (msb << 8);
    return result;
}