/*
* i2c.h
*
* Created: 08.06.2020 16:11:28
*  Author: anton
*/


#ifndef I2C_H_
#define I2C_H_

#define I2C_FREQUENCY			100000UL
//#define I2C_TIMEOUT				(F_CPU / I2C_FREQUENCY)
#define I2C_TIMEOUT				I2C_FREQUENCY
#include <stdio.h>
#include <avr/io.h>


void i2c_master_init(void);
int8_t i2c_start_for_address(uint8_t addr);
void i2c_end(void);
int8_t i2c_write_byte(uint8_t data);
int8_t i2c_read_byte_with_ack(uint8_t* data);
int8_t i2c_read_byte_with_non_ack(uint8_t* data);

#endif /* I2C_H_ */

