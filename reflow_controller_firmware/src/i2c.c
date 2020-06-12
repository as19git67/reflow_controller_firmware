#include <asf.h>
#include "i2c.h"

void i2c_master_init(void)
{
	TWSR = 0x00;
	TWBR = (F_CPU / I2C_FREQUENCY - 16UL) / 2UL;

	// enable TW
	TWCR = (1 << TWEN);
}

int8_t i2c_start_for_address(uint8_t addr)
{
	TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
	uint16_t timeout = I2C_TIMEOUT;
	while((TWCR & (1 << TWINT)) == 0) {
		timeout--;
		if (timeout == 0) {
			return -1;
		}
	}

	TWDR = addr;
	TWCR = (1 << TWINT) | ( 1 << TWEN);
	
	timeout = I2C_TIMEOUT;
	while((TWCR & (1 << TWINT)) == 0) {
		timeout--;
		if(timeout == 0) {
			return -2;
		}
	}
	return 1;
}

void i2c_end(void)
{
	TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

int8_t i2c_write_byte(uint8_t data)
{
	TWDR = data;
	TWCR = (1 << TWINT)|( 1 << TWEN);
	uint16_t timeout = I2C_TIMEOUT;
	while ((TWCR & (1 << TWINT)) == 0)
	{
		timeout--;
		if(timeout == 0) {
			return -3;
		}
	}
	return 1;
}

int8_t i2c_read_byte_with_ack(uint8_t *data)
{
	TWCR = (1<<TWINT) | (1<<TWEN) | (1<<TWEA);
	uint16_t timeout = I2C_TIMEOUT;
	while((TWCR & (1 << TWINT)) == 0)
	{
		timeout--;
		if (timeout == 0) {
			return -4;
		}
	}
	*data = TWDR;
	return 1;
}

int8_t i2c_read_byte_with_non_ack( uint8_t *data)
{
	TWCR = (1<<TWINT) | (1<<TWEN);
	uint16_t timeout = I2C_TIMEOUT;
	while((TWCR & (1 << TWINT)) == 0)
	{
		timeout--;
		if(timeout == 0) {
			return -5;
		}
	}
	*data = TWDR;
	return 1;
}
