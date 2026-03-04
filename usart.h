void usart_init(unsigned int ubrr);


void usart_transmit(uint8_t data);


uint8_t usart_receive();


void usart_print(const char *str);

void usart_println(const char *str);


void usart_receive_string(char *buffer, uint8_t limit);