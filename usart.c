#define F_CPU 16000000UL

#include<avr/io.h>
#include<avr/interrupt.h>
#include<util/delay.h>
#include<stdbool.h>


/* Routine: usart_init
Description:
This routine initializes the
usart as shown below.
------- INITIALIZATIONS -------
Baud rate: 9600 (Fck= 8MH)
Asynchronous mode
Transmitter on
Reciever on
Communication parameters: 8 Data ,1 Stop, no Parity
--------------------------------
parameters: ubrr to control the BAUD.
return value: None.*/
void usart_init(unsigned int ubrr){
UCSR0A=0;
UCSR0B=(1<<RXEN0)|(1<<TXEN0);
UBRR0H=(unsigned char)(ubrr>>8);
UBRR0L=(unsigned char)ubrr;
UCSR0C=(3 << UCSZ00);
return;
}


/* Routine: usart_transmit
Description:
This routine sends a byte of data
using usart.
parameters:
data: the byte to be transmitted
return value: None. */
void usart_transmit(uint8_t data){
while(!(UCSR0A&(1<<UDRE0)));
UDR0=data;
}

/* Routine: usart_receive
Description:
This routine receives a byte of data
from usart.
parameters: None.
return value: the received byte */
uint8_t usart_receive(){
while(!(UCSR0A&(1<<RXC0)));
return UDR0;
}



/* Routine: usart_print
Description: Sends a full string (e.g., "Hello")
*/
void usart_print(const char *str) {
    // Loop through the string until the null terminator \0 is reached
    for (int i = 0; str[i] != 0; i++) {
        usart_transmit(str[i]);
    }
}



void usart_println(const char *str) {
    usart_print(str);
    usart_transmit('\r'); // Carriage Return
    usart_transmit('\n'); // Line Feed
}

void usart_receive_string(char *buffer, uint8_t limit) {
    uint8_t i = 0;
    char c;

    while(1) {
        c = usart_receive(); // Wait for a character

        // Check if the character is 'Enter' (Newline or Carriage Return)
        if (c == '\r' || c == '\n') {
            buffer[i] = '\0'; // End the string with a Null terminator
            break; // Exit the loop
        }

        // Processing Backspace (optional, but helpful for user correction)
       

        // Store character if we haven't reached the buffer limit
        if (i < limit - 1) {
            buffer[i] = c;
            i++;
            
        }
    }
    
}



