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

// rotary encoder: A: PB2/INT2, B: PB4
#define ROTARY_ENC_A_DDR		DDRD
#define ROTARY_ENC_A_PORT		PORTD
#define ROTARY_ENC_A_READ		PIND
#define ROTARY_ENC_A_PIN		PIND3
#define ROTARY_ENC_B_DDR		DDRB
#define ROTARY_ENC_B_PORT		PORTB
#define ROTARY_ENC_B_READ		PINB
#define ROTARY_ENC_B_PIN		PINB2


// ok switch in rotary encode: PA0
#define ROTARY_ENC_SWITCH_DDR	DDRA
#define ROTARY_ENC_SWITCH_PORT	PORTA
#define ROTARY_ENC_SWITCH_READ	PINA
#define ROTARY_ENC_SWITCH_PIN	PINA0

// right (cancel) switch (SW3): PA4
#define SWITCH_3_DDR	DDRA
#define SWITCH_3_PORT	PORTA
#define SWITCH_3_READ	PINA
#define SWITCH_3_PIN	PINA4

// led in SW3: PA3
#define LED_SWITCH_3_DDR	DDRA
#define LED_SWITCH_3_PORT	PORTA
#define LED_SWITCH_3_PIN	PINA3

// left switch (SW2): PA2
#define SWITCH_2_DDR	DDRA
#define SWITCH_2_PORT	PORTA
#define SWITCH_2_READ	PINA
#define SWITCH_2_PIN	PINA2

// led in SW2: PA1
#define LED_SWITCH_2_DDR	DDRA
#define LED_SWITCH_2_PORT	PORTA
#define LED_SWITCH_2_PIN	PINA1

// LED ready PC6
#define LED_READY_DDR	DDRC
#define LED_READY_PORT	PORTC
#define LED_READY_PIN	PINC6

// OUT1
#define OUT_1_DDR	DDRD
#define OUT_1_PORT	PORTD
#define OUT_1_PIN	PIND5

// OUT2
#define OUT_2_DDR	DDRD
#define OUT_2_PORT	PORTD
#define OUT_2_PIN	PIND4

// OUT3
#define OUT_3_DDR	DDRD
#define OUT_3_PORT	PORTD
#define OUT_3_PIN	PIND6


#define spi_sclk_bit	7
#define spi_miso_bit	6
#define spi_mosi_bit	5
#define spi_cs1_bit     1
#define spi_cs0_bit     0

#define spi_pin		PINB
#define spi_port	PORTB
#define spi_ddr		DDRB

#endif // CONF_BOARD_H
