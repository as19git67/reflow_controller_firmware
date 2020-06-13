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

#include "main.h"
#include "spi.h"
#include "lcd.h"
#include "font.h"

volatile uint8_t timer_cnt;

volatile uint8_t state;

volatile uint8_t selected_profile;
float current_temp1;
float current_temp2;
float target_temp;
bool heater1_on;
bool heater2_on;
bool fan_on;

#include <avr/pgmspace.h>
const char profile_0[] PROGMEM = "Bleifrei";
const char profile_1[] PROGMEM = "Bleihaltig";
const char profile_2[] PROGMEM = "Pizza";

PGM_P const profiles[] PROGMEM = { profile_0, profile_1, profile_2 };

#define PROFILE_CNT 3

int main (void)
{
	timer_cnt = 0;
	
	board_init();
	spi_master_init();
	

	tmr_init();

	GICR |= 0x40; // Enable INT0


	lcd_init(LCD_DISP_ON);
	
	init_state();
	
	
	DDRD |= 1<<7;
	PORTD |= 1<<7;
	uint8_t led_counter = 0;
	bool on = true;
	
	while(true) {
		
		cli();
		ui_update();
		sei();
		
		if (timer_cnt > 0)
		{
			timer_cnt--;
		}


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
				
				// todo remove
				selected_profile++;
				if (selected_profile >= PROFILE_CNT) {
					selected_profile = 0;
				}
			}
		} else
		{
			led_counter++;
		}
		
		cli(); // don't allow interrupts
		
		// go into idle mode if timer is not 0
		if (timer_cnt == 0) {
			MCUCR &= ~((1<<SE) | (1<<SM2) | (1<<SM1) | (1<<SM0));
			MCUCR |= (1<<SE);
			sei();
			asm("sleep");
			MCUCR &= ~(1<<SE);
		}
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
	OCR0 = F_CPU / 1024/ 50; //156 at 8Mhz, 78 at 4Mhz (20ms Timer-Rate)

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
	
	switch(state) {
		case STATE_START:
		if (last_state != state){
			lcd_clrscr();
			lcd_puts("A.S. REFLOW");
			last_state = state;
		}

		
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
		lcd_clrscr();
		break;
		case STATE_REFLOW_STARTED:
		lcd_clrscr();
		break;
		case STATE_REFLOW_CANCEL_CONFIRMATION:
		lcd_clrscr();
		break;
		case STATE_REFLOW_CANCELED:
		lcd_clrscr();
		break;
		case STATE_REFLOW_FINISHED:
		lcd_clrscr();
		break;
	}
}