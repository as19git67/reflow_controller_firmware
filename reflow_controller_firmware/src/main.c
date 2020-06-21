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
#include "pid.h"

volatile uint8_t timer_cnt;


volatile uint8_t state;

volatile uint8_t selected_profile;
float current_temp1;
float current_temp2;
float target_temp;
bool heater1_on;
bool heater2_on;
bool fan_on;

#define PROFILE_CNT 5

const char profile_name_0[] PROGMEM = "Bleifrei";
const char profile_name_1[] PROGMEM = "Bleihaltig";
const char profile_name_2[] PROGMEM = "Pizza";
const char profile_name_3[] PROGMEM = "Baguette";
const char profile_name_4[] PROGMEM = "Toast";

PGM_P const profile_names[] PROGMEM = { profile_name_0, profile_name_1, profile_name_2, profile_name_3, profile_name_4 };


const Profile_t profile_0 = { .soakTemp = 180, .soakDuration = 110, .rampUpRate = 3.0, .peakTemp = 250, .peakDuration = 25, .rampDownRate = 5.0 };
const Profile_t profile_1 = { .soakTemp = 140, .soakDuration = 110, .rampUpRate = 3.0, .peakTemp = 230, .peakDuration = 20, .rampDownRate = 5.0 };
const Profile_t profile_2 = { .soakTemp = 200, .soakDuration =  10, .rampUpRate = 5.0, .peakTemp = 240, .peakDuration = 600, .rampDownRate = 3.0 };
const Profile_t profile_3 = { .soakTemp = 160, .soakDuration =  10, .rampUpRate = 5.0, .peakTemp = 180, .peakDuration = 900, .rampDownRate = 3.0 };
const Profile_t profile_4 = { .soakTemp = 180, .soakDuration =  10, .rampUpRate = 5.0, .peakTemp = 180, .peakDuration = 360, .rampDownRate = 3.0 };


#define REFLOW_STAGES_CNT 4

const char reflow_stage_name_0[] PROGMEM = "preheat";
const char reflow_stage_name_1[] PROGMEM = "soak";
const char reflow_stage_name_2[] PROGMEM = "reflow";
const char reflow_stage_name_3[] PROGMEM = "cooldown";

PGM_P const reflow_stage_names[] PROGMEM = { reflow_stage_name_0, reflow_stage_name_1, reflow_stage_name_2, reflow_stage_name_3 };

static uint8_t reflow_stage = REFLOW_STAGE_PREHEAT;

pidData_t pid;	// PID controller instance data
static int16_t pid_result = 0;
volatile uint32_t zeroCrossTicks = 0;

uint16_t ticks_per_second = 1000;
static uint16_t ticks_count = 0;
static uint16_t pid_sample_ticks_count = 0;
static uint16_t total_seconds_count = 0;
static uint16_t seconds_duration = 0;
static float prev1_temp1 = 0.0;
static float prev1_temp2 = 0.0;
static float prev2_temp1 = 0.0;
static float prev2_temp2 = 0.0;

int main (void)
{
	const Profile_t profiles[] = { profile_0, profile_1, profile_2, profile_3, profile_4 };

	timer_cnt = 0;
	
	board_init();
	spi_master_init();
	
	tmr_init();

	//MCUCSR |= (1<<ISC2);
	//GICR |= (1<<INT2);                 // Enable external interrupt INT2

	lcd_init(LCD_DISP_ON);
	
	init_state();
	
	
	DDRD |= 1<<7;
	PORTD |= 1<<7;
	
	ROTARY_ENC_A_DDR  &= ~(1<<ROTARY_ENC_A_PIN); // input
	ROTARY_ENC_A_PORT &= ~(1<<ROTARY_ENC_A_PIN); // no pullup
	ROTARY_ENC_B_DDR  &= ~(1<<ROTARY_ENC_B_PIN); // input
	ROTARY_ENC_B_PORT &= ~(1<<ROTARY_ENC_B_PIN); // no pullup
	

	ROTARY_ENC_SWITCH_DDR &= ~(1<<ROTARY_ENC_SWITCH_PIN); // input
	ROTARY_ENC_SWITCH_PORT |= (1<<ROTARY_ENC_SWITCH_PIN); // pullup

	SWITCH_1_DDR &= ~(1<<SWITCH_1_PIN); // input
	SWITCH_1_PORT |= (1<<SWITCH_1_PIN); // pullup
	

	while(true) {
		
		if (state == STATE_REFLOW_STARTED) {
			switch(reflow_stage) {
				case REFLOW_STAGE_PREHEAT:
				if (pid_sample_ticks_count == 0) {
		Profile_t profile = profiles[selected_profile];
					pid_result = pid_controller(profile.soakTemp, (prev1_temp1 + prev1_temp2)/2, &pid);
				}
				// todo if temp and time reached: pid init with new values and set reflow_stage to REFLOW_STAGE_SOAK
				// todo if temp not reached in time: error -> stop process
				break;
				case REFLOW_STAGE_SOAK:
				if (pid_sample_ticks_count == 0) {
		Profile_t profile = profiles[selected_profile];
					// todo calc setpoint depending on time
					pid_result = pid_controller(profile.soakTemp, (prev1_temp1 + prev1_temp2)/2, &pid);
				}
				// todo if temp and time reached: pid init with new values and set reflow_stage to REFLOW_STAGE_REFLOW
				// todo if temp not reached in time: error -> stop process
				break;
				case REFLOW_STAGE_REFLOW:
				if (pid_sample_ticks_count == 0) {
		Profile_t profile = profiles[selected_profile];
					// todo calc setpoint depending on time
					pid_result = pid_controller(profile.peakTemp - 5, (prev1_temp1 + prev1_temp2)/2, &pid);
				}
				// todo
				break;
				case REFLOW_STAGE_COOLDOWN:
				break;
			}
		}

		if (timer_cnt >= 50)
		{
			timer_cnt = 0;
		Profile_t profile = profiles[selected_profile];

			// check rotary encoder push button switch
			check_switch_rotary_encoder(profile);

			// check cancel push button switch
			check_switch_cancel();
			
			blink_led();
			
			if (state == STATE_REFLOW_STARTED) {
				read_temperature();
			}
			
			// update ui depending on state and values
			ui_update(profile);
		}

		cli(); // don't allow interrupts
		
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

void init_state()
{
	state = STATE_START;
	selected_profile = 0;
	current_temp1 = 0.0;
	current_temp2 = 0.0;
	target_temp = 0;
	heater1_on = false;
	heater2_on = false;
	fan_on = false;
	
	pid_result = 0;
}


void ui_update(Profile_t profile)
{
	const uint8_t char_per_line = DISPLAY_WIDTH-sizeof(FONT[0]);
	char tmp[char_per_line+1];
	char line[char_per_line+1];
	char stage_name[char_per_line+1];

	static uint8_t last_state = -1;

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
			
			strncpy_P(tmp, (PGM_P)pgm_read_word(&(profile_names[i])), char_per_line+1);
			
			if (i == selected_profile) {
				snprintf(line, char_per_line, "->%s", tmp);
				//	lcd_puts("->*");
			}
			else
			{
				snprintf(line, char_per_line, "  %s", tmp);
				//	lcd_puts("  *");
			}
			lcd_puts(line);
		}
		break;
		case STATE_PROFILE_SELECTED:
		lcd_gotoxy(0, 2);
		strncpy_P(tmp, (PGM_P)pgm_read_word(&(profile_names[selected_profile])), char_per_line+1);
		snprintf(line, char_per_line, "Profile:  %s", tmp);
		lcd_puts(line);
		lcd_gotoxy(0, 4);
		lcd_puts("Starten?");
		break;
		case STATE_REFLOW_STARTED:
		lcd_gotoxy(0, 1);
		strncpy_P(tmp, (PGM_P)pgm_read_word(&(profile_names[selected_profile])), char_per_line+1);
		strncpy_P(stage_name, (PGM_P)pgm_read_word(&(reflow_stage_names[reflow_stage])), char_per_line+1);
		snprintf(line, char_per_line, "%s %s", stage_name, tmp);
		lcd_puts(line);
		lcd_gotoxy(0, 2);
		// todo: use real target temp
		snprintf(line, char_per_line, "Target: %dC P: %d", profile.soakTemp, pid_result);
		lcd_puts(line);
		lcd_gotoxy(0, 3);
		snprintf(line, char_per_line, "T1: %5.1fC T2: %5.1fC", current_temp1, current_temp2);
		lcd_puts(line);
		lcd_gotoxy(0, 4);
		snprintf(line, char_per_line, "H1: %s H2: %s F: %s", heater1_on ? "1":"0", heater2_on ? "1":"0", fan_on ? "1":"0");
		lcd_puts(line);
		lcd_gotoxy(0, 5);
		{
			uint8_t minutes_running = total_seconds_count / 60;
			uint8_t seconds_running = total_seconds_count - minutes_running * 60;

			int16_t seconds_remaining = seconds_duration - total_seconds_count;
			if (seconds_remaining < 0) {
				seconds_remaining = 0;
			}
			uint8_t minutes_left = seconds_remaining / 60;
			uint8_t seconds_left = seconds_remaining - minutes_left * 60;
			snprintf(line, char_per_line, "t: %02d:%02d left: %02d:%02d", minutes_running, seconds_running, minutes_left, seconds_left);
		}
		lcd_puts(line);
		lcd_gotoxy(0, 6);
		{
			float diff_temp = (current_temp1 + current_temp2) / 2 - target_temp;
			snprintf(line, char_per_line, "Tdiff: %5.1fC", diff_temp);
		}
		lcd_puts(line);
		lcd_gotoxy(0, 7);
		snprintf(line, char_per_line, "T1 %4.1fC/s T2 %4.1fC/s", prev1_temp1 - prev2_temp1, prev1_temp2 - prev2_temp2);
		lcd_puts(line);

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

void update_state_for_ok(Profile_t profile)
{
	switch(state) {
		case STATE_START:
		state = STATE_PROFILE_SELECTED;
		break;
		case STATE_PROFILE_SELECTED:
		// => start reflow process

		ticks_count = 0;
		total_seconds_count = 0;
		prev1_temp1 = 0.0;
		prev1_temp2 = 0.0;
		prev2_temp1 = 0.0;
		prev2_temp2 = 0.0;

		seconds_duration = profile.soakDuration + (profile.peakTemp - 5 - profile.soakTemp) / profile.rampUpRate + profile.peakDuration + (profile.peakTemp - 20) / profile.rampDownRate;
		reflow_stage = REFLOW_STAGE_PREHEAT;
		target_temp = profile.soakTemp;
		pid_init(PID_KP_PREHEAT, PID_KI_PREHEAT, PID_KD_PREHEAT, &pid);
		reflow_stage = REFLOW_STAGE_PREHEAT;
		state = STATE_REFLOW_STARTED;
		pid_sample_ticks_count = 0;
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

ISR(TIMER0_COMP_vect)
{
	rotary_encoder_check();

	timer_cnt++;
	
	ticks_count++;
	if (ticks_count > ticks_per_second) {
		total_seconds_count++;
		ticks_count = 0;
		prev2_temp1 = prev1_temp1;
		prev2_temp2 = prev1_temp2;
		prev1_temp1 = current_temp1;
		prev1_temp2 = current_temp2;
	}
	
	if (state == STATE_REFLOW_STARTED) {
		pid_sample_ticks_count++;
		if (pid_sample_ticks_count > PID_SAMPLE_TIME_MS) {
			pid_sample_ticks_count = 0;
		}
	}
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

void read_temperature(void)
{
	// todo
	float r1 = rand() / (float)RAND_MAX;
	current_temp1 += r1;
	float r2 = rand() / (float)RAND_MAX;
	current_temp2 += r2;
}

void rotary_encoder_check()
{
	const uint8_t min_detections = 10;
	const uint8_t pulses_per_step = 4;
	static bool a_curr = 0;
	static bool b_curr = 0;
	static bool a_prev_step = 0;
	static bool b_prev_step = 0;
	static uint8_t a_cnt = 0;
	static uint8_t b_cnt = 0;
	static int8_t diff = 0;
	
	bool a = PHASE_A != 0;
	bool b = PHASE_B != 0;

	if (a == a_curr) {
		a_cnt = 0;
	}
	else
	{
		a_cnt++;
	}
	// set a_curr only if it was detected at lease 10 times
	if (a_cnt>= min_detections) {
		a_curr = a;
		a_cnt = 0;
	}

	if (b == b_curr) {
		b_cnt = 0;
	}
	else
	{
		b_cnt++;
	}
	// set b_curr only if it was detected at lease 10 times
	if (b_cnt>=min_detections) {
		b_curr = b;
		b_cnt = 0;
	}
	
	// forward:  00 10 11 01
	// A: 0110
	// B: 0011
	if ((!a_prev_step && !b_prev_step && a_curr && !b_curr) || (a_prev_step && !b_prev_step && a_curr && b_curr) || (a_prev_step && b_prev_step && !a_curr && b_curr) || (!a_prev_step && b_prev_step && !a_curr && !b_curr)) {
		diff++;
		a_prev_step = a_curr;
		b_prev_step = b_curr;
	}
	else
	{
		// backward: 01 11 10 00
		// A: 0110
		// B: 1100
		if ((!a_prev_step && b_prev_step && a_curr && b_curr) || (a_prev_step && b_prev_step && a_curr && !b_curr) || (a_prev_step && !b_prev_step && !a_curr && !b_curr) || (!a_prev_step && !b_prev_step && !a_curr && b_curr)) {
			diff--;
			a_prev_step = a_curr;
			b_prev_step = b_curr;
		}
	}
	if (diff >= pulses_per_step) {
		update_state_for_rotary(true);
		diff = 0;
		} else {
		if (diff < (-1 * pulses_per_step)) {
			update_state_for_rotary(false);
			diff = 0;
		}
	}
}

void check_switch_rotary_encoder(Profile_t profile)
{
	static uint8_t rotary_switch_counter = 0;
	static bool rotary_switch_off = true;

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
				update_state_for_ok(profile);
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
}

void check_switch_cancel()
{
	static uint8_t cancel_switch_counter = 0;
	static bool switch_1_off = true;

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
}

void blink_led()
{
	static 	uint8_t led_counter = 0;
	static bool on = true;

	if (led_counter >= 20) {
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
