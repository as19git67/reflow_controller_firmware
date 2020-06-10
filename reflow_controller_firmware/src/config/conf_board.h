/**
 * \file
 *
 * \brief User board configuration template
 *
 */
/*
 * Support and FAQ: visit <a href="https://www.microchip.com/support/">Microchip Support</a>
 */

#ifndef CONF_BOARD_H
#define CONF_BOARD_H

#define F_CPU 4000000UL

#define spi_sclk_bit	7
#define spi_miso_bit	6
#define spi_mosi_bit	5
#define spi_cs4_bit     4
#define spi_cs3_bit     3
#define spi_cs2_bit     2
#define spi_cs1_bit     1
#define spi_cs0_bit     0

#define spi_pin		PINB
#define spi_port	PORTB
#define spi_ddr		DDRB

#endif // CONF_BOARD_H
