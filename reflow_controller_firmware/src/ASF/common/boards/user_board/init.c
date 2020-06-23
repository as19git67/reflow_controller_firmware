/**
* \file
*
* \brief User board initialization template
*
*/
/*
* Support and FAQ: visit <a href="https://www.microchip.com/support/">Microchip Support</a>
*/

#include <asf.h>
#include <board.h>
#include <conf_board.h>
#include "main.h"

void board_init(void)
{
	/* This function is meant to contain board-specific initialization code
	* for, e.g., the I/O pins. The initialization can rely on application-
	* specific board configuration, found in conf_board.h.
	*/
	
	// ready LED
	LED_READY_DDR |= (1<<LED_READY_PIN);
	LED_READY_PORT |= (1<<LED_READY_PIN);	// switch LED on
	
	ROTARY_ENC_A_DDR  &= ~(1<<ROTARY_ENC_A_PIN); // input
	ROTARY_ENC_A_PORT &= ~(1<<ROTARY_ENC_A_PIN); // no pullup
	ROTARY_ENC_B_DDR  &= ~(1<<ROTARY_ENC_B_PIN); // input
	ROTARY_ENC_B_PORT &= ~(1<<ROTARY_ENC_B_PIN); // no pullup
	

	ROTARY_ENC_SWITCH_DDR &= ~(1<<ROTARY_ENC_SWITCH_PIN); // input
	ROTARY_ENC_SWITCH_PORT &= ~(1<<ROTARY_ENC_SWITCH_PIN); // no pullup

	SWITCH_2_DDR &= ~(1<<SWITCH_2_PIN); // input
	SWITCH_2_PORT &= ~(1<<SWITCH_2_PIN); // no pullup
	LED_SWITCH_2_DDR |= (1<<LED_SWITCH_2_PIN);	

	SWITCH_3_DDR &= ~(1<<SWITCH_3_PIN); // input
	SWITCH_3_PORT &= ~(1<<SWITCH_3_PIN); // no pullup
	LED_SWITCH_3_DDR |= (1<<LED_SWITCH_3_PIN);

	OUT_1_DDR |= (1<<OUT_1_PIN);
	OUT_1_PORT  &= ~(1<<OUT_1_PIN);
	OUT_2_DDR |= (1<<OUT_2_PIN);
	OUT_2_PORT  &= ~(1<<OUT_2_PIN);
	OUT_3_DDR |= (1<<OUT_3_PIN);
	OUT_3_PORT  &= ~(1<<OUT_3_PIN);
}
