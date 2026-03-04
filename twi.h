//initialize TWI clock
void twi_init(void);

//Read one byte from the twi device (request more data from device)
unsigned char twi_readAck(void);
unsigned char twi_readNak(void);

// Issues a start condition and sends address and transfer direction.
// return 0 = device accessible, 1= failed to access device
unsigned char twi_start(unsigned char address);

// Send start condition, address, transfer direction.
// Use ack polling to wait until device is ready
void twi_start_wait(unsigned char address);

// Send one byte to twi device. Return 0 if write successful or 1 if write failed
unsigned char twi_write(unsigned char data);

// Send repeated start condition, address, transfer direction
//Return: 0 device accessible
//        1 failed to access device
unsigned char twi_rep_start(unsigned char address);

// Terminates the data transfer and releases the twi bus
void twi_stop(void);
