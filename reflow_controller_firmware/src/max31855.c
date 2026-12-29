/*
* max31855.c
*
* Created: 23.06.2020 15:55:30
*  Author: anton
*/
#include <inttypes.h>
#include <asf.h>
#include <avr/io.h>
#include "spi.h"
#include "max31855.h"

MAX31855_t max31855_read(uint8_t channel)
{
	MAX31855_t max31855;
	uint8_t data[4];
	uint8_t spi_cs_bit;
	
	//Switch CS to low to initiate data transfer
	switch(channel)
	{
		case 0:
		spi_cs_bit = spi_cs0_bit;
		break;
		case 1:
		spi_cs_bit = spi_cs1_bit;
		break;
		default:
		max31855.have_error = true;
		max31855.temp = 0;
		max31855.ic_temp = 0;
		return max31855;
	}
	
	spi_port &= ~(1<<spi_cs_bit);
	
	data[0] = spi_master_transmit(0xFF);
	data[1] = spi_master_transmit(0xFF);
	data[2] = spi_master_transmit(0xFF);
	data[3] = spi_master_transmit(0xFF);
	
	spi_port |= (1<<spi_cs_bit);

	uint16_t t = ((data[0]<<8) | (data[1]));
	
	// all bits 0 means that the chip doesn't answer (would otherwise be taken as valid 0 degrees)
	bool no_answer = (data[0] | data[1] | data[2] | data[3]) == 0;

	// error bit set?
	if((t & 0x1) != 0 || no_answer){
		max31855.have_error = true;
	} else {
		max31855.have_error = false;
	}
	
	max31855.temp = (double)((t & 0x7fff) >> 2);
	max31855.temp = max31855.temp/4;
	if((t & 0x8000) != 0) {
		max31855.temp = max31855.temp * -1.0;
	}

	uint16_t t2 = ((data[2]<<8) | (data[3]));
	if ((t2 & 0x1) != 0) {
		max31855.open_circuit = true;
	} else {
		max31855.open_circuit = false;
	}
	if ((t2 & 0x2) != 0) {
		max31855.short_circuited_gnd = true;
	} else {
		max31855.short_circuited_gnd = false;
	}
	if ((t2 & 0x4) != 0) {
		max31855.short_circuited_vcc = true;
	} else {
		max31855.short_circuited_vcc = false;		
	}
	max31855.ic_temp = (double)((t2 & 0x7fff) >> 4);
	max31855.ic_temp = max31855.ic_temp/4;
	if((t2 & 0x8000) != 0) {
		max31855.ic_temp = max31855.ic_temp * -1.0;
	}

	return max31855;
}