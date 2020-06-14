/**
* \file
*
* \brief Empty user application template
*
*/

/**
* \mainpage User Application template doxygen documentation
*
* \par Empty user application template
*
* Bare minimum empty user application template
*
* \par Content
*
* -# Include the ASF header files (through asf.h)
* -# "Insert system clock initialization code here" comment
* -# Minimal main function that starts with a call to board_init()
* -# "Insert application code here" comment
*
*/

/*
* Include header files for all drivers that have been imported from
* Atmel Software Framework (ASF).
*/
/*
* Support and FAQ: visit <a href="https://www.microchip.com/support/">Microchip Support</a>
*/
#include <inttypes.h>
#include <asf.h>
#include <avr/io.h>
#include <string.h>
#include <stdio.h>
#include <avr/pgmspace.h>

#include "main.h"
#include "spi.h"
#include "lcd.h"
#include "font.h"

volatile uint8_t timer_cnt;
volatile uint8_t rotary_wait = 0;


volatile uint8_t state;

volatile uint8_t selected_profile;
float current_temp1;
float current_temp2;
float target_temp;
bool heater1_on;
bool heater2_on;
bool fan_on;


const char profile_0[] PROGMEM = "Bleifrei";
const char profile_1[] PROGMEM = "Bleihaltig";
const char profile_2[] PROGMEM = "Pizza";

PGM_P const profiles[] PROGMEM = { profile_0, profile_1, profile_2 };

#define PROFILE_CNT 3


volatile bool last_val_a = true;


int main (void)
{
	timer_cnt = 0;
	
	board_init();
	spi_master_init();
	

	tmr_init();

	//MCUCSR &=  ~(1<<ISC2);	// interrupt at falling edge
	//MCUCSR = 0;
	//GICR |= (1<<6) |(1<<5); // Enable INT0 and INT2
	//GICR |= (1<<6); // Enable INT0


	lcd_init(LCD_DISP_ON);
	
	init_state();
	
	
	DDRD |= 1<<7;
	PORTD |= 1<<7;
	uint8_t led_counter = 0;
	bool on = true;
	
	ROTARY_ENC_A_DDR  &= ~(1<<ROTARY_ENC_A_PIN); // input
	ROTARY_ENC_A_PORT &= ~(1<<ROTARY_ENC_A_PIN); // no pullup
	ROTARY_ENC_B_DDR  &= ~(1<<ROTARY_ENC_B_PIN); // input
	ROTARY_ENC_B_PORT &= ~(1<<ROTARY_ENC_B_PIN); // no pullup
	

	ROTARY_ENC_SWITCH_DDR &= ~(1<<ROTARY_ENC_SWITCH_PIN); // input
	ROTARY_ENC_SWITCH_PORT |= (1<<ROTARY_ENC_SWITCH_PIN); // pullup
	uint8_t rotary_switch_counter = 0;
	bool rotary_switch_off = true;

	SWITCH_1_DDR &= ~(1<<SWITCH_1_PIN); // input
	SWITCH_1_PORT |= (1<<SWITCH_1_PIN); // pullup
	uint8_t cancel_switch_counter = 0;
	bool switch_1_off = true;

	uint8_t rot_a_low = 0;

	while(true) {
		
		cli();

		if (timer_cnt == 20)
		{
			timer_cnt = 0;
		}
		
		uint8_t val_a = ROTARY_ENC_A_READ;
		bool rotary_a = (val_a & (1<<ROTARY_ENC_A_PIN)) != 0;
		uint8_t val_b = ROTARY_ENC_B_READ;
		bool rotary_b = (val_b & (1<<ROTARY_ENC_B_PIN)) != 0;

		if (last_val_a == true && rotary_a == false) {
			rot_a_low++;
			if (rot_a_low == 2) {
				update_state_for_rotary(rotary_a == rotary_b); // forward (clockwise)
				last_val_a = rotary_a;
			}
		}
		if (rotary_a) {
			rot_a_low = 0;
			last_val_a = rotary_a;
		}
		

		if (timer_cnt == 0) {
			// check rotary encoder push button switch
			bool rotary_sw_active = (ROTARY_ENC_SWITCH_READ & (1<<ROTARY_ENC_SWITCH_PIN)) == 0;	// low active
			if (rotary_sw_active) {
				if (rotary_switch_counter < 2) {
					rotary_switch_counter++;
				}
				else
				{
					// rotary encoder switch pressed
					if (rotary_switch_off) {
						rotary_switch_off = false;
						update_state_for_ok();
					}
				}
			}
			else
			{
				if (rotary_switch_counter == 2) {	// if pressed was recognized
					rotary_switch_off = true;
				}
				rotary_switch_counter = 0;
			}

			// check cancel push button switch
			bool sw_1_active = (SWITCH_1_READ & (1<<SWITCH_1_PIN)) == 0;	// low active
			if (sw_1_active) {
				if (cancel_switch_counter < 2) {
					cancel_switch_counter++;
				}
				else
				{
					// cancel switch pressed
					if (switch_1_off) {
						switch_1_off = false;
						update_state_for_cancel();
					}
				}
			}
			else
			{
				if (cancel_switch_counter == 2) {	// if pressed was recognized
					switch_1_off = true;
				}
				cancel_switch_counter = 0;
			}

			// update ui depending on state and values
			ui_update();
			

			if (led_counter >= 25) {
				led_counter = 0;
				if (on) {
					PORTD &= ~(1<<7);
					on = false;
				}
				else
				{
					PORTD |= 1<<7;
					on = true;
				}
			}
			else
			{
				led_counter++;
			}
		}
		//sei();

		//cli(); // don't allow interrupts
		
		// go into idle mode if timer is not 0
		//		if (timer_cnt == 0) {
		MCUCR &= ~((1<<SE) | (1<<SM2) | (1<<SM1) | (1<<SM0));
		MCUCR |= (1<<SE);
		sei();
		asm("sleep");
		MCUCR &= ~(1<<SE);
		//		}
		sei();
		
	} // while

}


ISR(TIMER0_COMP_vect)
{
	timer_cnt++;
}


void tmr_init(void)
{
	TCCR0 = ((1<<WGM01) | (1<<CS02) | (1<<CS00)); // CTC-Mode, Prescaler = 1024
	OCR0 = F_CPU / 1024/ 1000; // 4 at 4Mhz (1ms Timer-Rate)
	//	TCCR0 = ((1<<WGM01) | (1<<CS02)); // CTC-Mode, Prescaler = 256
	//	OCR0 = F_CPU / 256/ 50; // 203 at 4Mhz (2ms Timer-Rate)

	// switch on timer interrupts
	TIMSK |= (1<<OCIE0);
}

void init_state()
{
	state = STATE_START;
	selected_profile = 0;
	current_temp1 = 0.0;
	current_temp2 = 0.0;
	target_temp = 0;
	heater1_on = false;
	heater2_on = true;
	fan_on = false;
}

volatile uint8_t last_state = -1;

void ui_update()
{
	const uint8_t char_per_line = DISPLAY_WIDTH-sizeof(FONT[0]);
	char tmp[char_per_line+1];
	char line[char_per_line+1];

	if (last_state != state)
	{
		lcd_clrscr();
		lcd_puts("A.S. REFLOW Maschine");
		last_state = state;
	}
	
	switch(state) {
		case STATE_START:
		
		for (uint8_t i = 0; i < PROFILE_CNT; i++) {
			lcd_gotoxy(0, 2+i);
			
			strcpy_P(tmp, (PGM_P)pgm_read_word(&(profiles[i])));
			
			if (i == selected_profile) {
				sprintf(line, "->%s", tmp);
				//	lcd_puts("->*");
			}
			else
			{
				sprintf(line, "  %s", tmp);
				//	lcd_puts("  *");
			}
			lcd_puts(line);
		}
		break;
		case STATE_PROFILE_SELECTED:
		lcd_gotoxy(0, 2);
		strcpy_P(tmp, (PGM_P)pgm_read_word(&(profiles[selected_profile])));
		sprintf(line, "Profile:  %s", tmp);
		lcd_puts(line);
		lcd_gotoxy(0, 4);
		lcd_puts("Starten?");
		break;
		case STATE_REFLOW_STARTED:
		lcd_gotoxy(0, 2);
		lcd_puts("reflowing...");
		break;
		case STATE_REFLOW_CANCEL_CONFIRMATION:
		lcd_gotoxy(0, 3);
		lcd_puts("Reflow abbrechen?");
		break;
		case STATE_REFLOW_CANCELED:
		lcd_gotoxy(0, 3);
		lcd_puts("Reflow abgebrochen");
		lcd_gotoxy(0, 5);
		lcd_puts("OK => Anfang");
		break;
		case STATE_REFLOW_FINISHED:
		lcd_gotoxy(0, 3);
		lcd_puts("Reflow fertig");
		lcd_gotoxy(0, 5);
		lcd_puts("OK => Anfang");
		break;
	}
}

void update_state_for_ok()
{
	switch(state) {
		case STATE_START:
		state = STATE_PROFILE_SELECTED;
		break;
		case STATE_PROFILE_SELECTED:
		state = STATE_REFLOW_STARTED;
		break;
		case STATE_REFLOW_STARTED:
		break;
		case STATE_REFLOW_CANCEL_CONFIRMATION:
		// todo call function to abort reflow
		state = STATE_REFLOW_CANCELED;
		break;
		case STATE_REFLOW_CANCELED:
		state = STATE_START;
		break;
		case STATE_REFLOW_FINISHED:
		state = STATE_START;
		break;
	}
}

void update_state_for_cancel()
{
	switch(state) {
		case STATE_START:
		break;
		case STATE_PROFILE_SELECTED:
		state = STATE_START;
		break;
		case STATE_REFLOW_STARTED:
		state = STATE_REFLOW_CANCEL_CONFIRMATION;
		break;
		case STATE_REFLOW_CANCEL_CONFIRMATION:
		state = STATE_REFLOW_STARTED;	// cancellation aborted
		break;
		case STATE_REFLOW_CANCELED:
		break;
		case STATE_REFLOW_FINISHED:
		break;
	}
}


void update_state_for_rotary(bool forward)
{
	switch(state) {
		case STATE_START:
		if (forward) {
			if (selected_profile >= (PROFILE_CNT - 1)) {
				selected_profile = 0;
			}
			else
			{
				selected_profile++;
			}
		}
		else
		{
			if (selected_profile == 0) {
				selected_profile = PROFILE_CNT - 1;
			}
			else
			{
				selected_profile--;
			}

		}
		break;
		case STATE_PROFILE_SELECTED:
		break;
		case STATE_REFLOW_STARTED:
		break;
		case STATE_REFLOW_CANCEL_CONFIRMATION:
		break;
		case STATE_REFLOW_CANCELED:
		break;
		case STATE_REFLOW_FINISHED:
		break;
	}
}

