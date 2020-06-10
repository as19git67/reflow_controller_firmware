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

#include "spi.h"

//#include "lcd.h"

void tmr_init(void);

volatile uint8_t timer_cnt;


int main (void)
{
	timer_cnt = 0;
	
	board_init();
	spi_master_init();
	

	tmr_init();

	GICR |= 0x40; // Enable INT0


	//lcd_init(LCD_DISP_ON);    // init lcd and turn on
	//lcd_puts("Hello World\r\n");
	//lcd_puts("Hello World\r\n");
	
	
	DDRD |= 1<<7;
	PORTD |= 1<<7;
	uint8_t led_counter = 0;
	bool on = true;
	
	while(true) {
		
		cli();
		// todo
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
