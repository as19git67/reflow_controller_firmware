/*
* spi.c
*
* Created: 08.06.2020 16:11:06
*  Author: anton
*/

#include <inttypes.h>
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/interrupt.h>

#include "config/conf_board.h"

#include "spi.h"

#define set_bit(sfr,bit)	(_SFR_BYTE(sfr) |= (1<<bit))
#define clear_bit(sfr,bit)	(_SFR_BYTE(sfr) &= ~(1<<bit))

void spi_master_init(void)
{
	// SPI DDR = PORTB
	// configure SCLK, MOSI und CSX as output
	// IMPORTANT: for a SPI master it is necessary to specify SS (PB4) as output or held high to ensure master mode
	spi_ddr |= (1<<spi_sclk_bit) | (1<<spi_mosi_bit) | (1<<spi_cs0_bit) | (1<<spi_cs1_bit) | (1<<PINB4);

	// configure MISO as input
	spi_ddr &= (uint8_t) ~(1<<spi_miso_bit);

	// set all CSX high
	spi_port |= (1<<spi_cs0_bit) | (1<<spi_cs1_bit);

	// set SCLK and MOSI low
	spi_port &= (uint8_t) ~((1<<spi_sclk_bit) & (1<<spi_mosi_bit));

	SPCR = 0x50; // SPI enabled, Master mode
	SPSR = 0x00;  // normal speed
//	SPSR = 0x01; //0x00;  //0x01; 0x01 = Double SPI Speed
}

uint8_t spi_master_transmit(uint8_t data)
{
	SPDR = data;
	while (!(SPSR & (1<<SPIF)));
	uint8_t data_read = SPDR;
	return data_read;
}