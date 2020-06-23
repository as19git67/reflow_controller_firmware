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

volatile uint8_t selected_profile_idx;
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

const Profile_t* p_selected_profile;

#define REFLOW_STAGES_CNT 4

const char reflow_stage_name_0[] PROGMEM = "preheat";
const char reflow_stage_name_1[] PROGMEM = "soak";
const char reflow_stage_name_2[] PROGMEM = "reflow";
const char reflow_stage_name_3[] PROGMEM = "cooldown";

PGM_P const reflow_stage_names[] PROGMEM = { reflow_stage_name_0, reflow_stage_name_1, reflow_stage_name_2, reflow_stage_name_3 };

uint8_t reflow_stage = REFLOW_STAGE_PREHEAT;

pidData_t pid;	// PID controller instance data
static int16_t pid_result = 0;
volatile uint32_t zero_cross_ticks = 0;
volatile float ticks_for_half_sinus_wave = 0;
volatile bool do_zero_cross_measurement = true;
const uint16_t zero_cross_measurements = 1000;
volatile uint16_t zero_cross_measurement_cnt = 0;

uint16_t ticks_per_second = 1000;
static uint16_t ticks_count = 0;
static uint16_t pid_sample_ticks_count = 0;
static uint16_t total_seconds_count = 0;
static uint16_t seconds_duration = 0;

float temp_measurements[TEMP_MEASUREMENTS][TEMP_SENSORS_CNT];
uint8_t temp_measurements_cnt = 0;

// avg temps for each sensor measured at the last second and one second before
float prev_temps[2][TEMP_SENSORS_CNT];


int main (void)
{
	const Profile_t profiles[] = { profile_0, profile_1, profile_2, profile_3, profile_4 };

	timer_cnt = 0;
	
	board_init();
	spi_master_init();
	
	tmr_init();

	//MCUCSR |= (1<<ISC2);
	//GICR |= (1<<INT2);                 // Enable external interrupt INT2
	MCUCR |= (1<<ISC01);
	MCUCR &= ~(1<<ISC00);
	GICR |= (1<<INT0);                 // Enable external interrupt INT0	(zero cross)

	lcd_init(LCD_DISP_ON);
	
	init_state();
	
	
	

	while(true) {
		p_selected_profile = &profiles[selected_profile_idx];

		if (state == STATE_REFLOW_STARTED && pid_sample_ticks_count) {
			update_pid();
		}

		if (timer_cnt >= 50)
		{
			timer_cnt = 0;

			// check rotary encoder push button switch
			check_switch_rotary_encoder(p_selected_profile);

			// check cancel push button switch
			check_switch_cancel();
			
			blink_led();
			
			if (state == STATE_REFLOW_STARTED) {
				read_temperature();
			}
			
			// update ui depending on state and values
			ui_update(p_selected_profile);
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
	selected_profile_idx = 0;
	target_temp = 0;
	heater1_on = false;
	heater2_on = false;
	fan_on = false;
	
	pid_result = 0;
	for (uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
		prev_temps[0][i] = 0.0;
		prev_temps[1][i] = 0.0;
		temp_measurements[0][i] = 0;
		temp_measurements_cnt = 1;
	}
}


void update_pid()
{
	if (temp_measurements_cnt > 0) {
		
		float average_temp = 0.0;
		for(uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
			average_temp = average_temp + temp_measurements[temp_measurements_cnt -1][i];	// take latest temperatures
		}
		average_temp = average_temp / TEMP_SENSORS_CNT;
		
		switch(reflow_stage) {
			case REFLOW_STAGE_PREHEAT:
			pid_result = pid_controller(p_selected_profile->soakTemp, average_temp, &pid);
			// todo if temp and time reached: pid init with new values and set reflow_stage to REFLOW_STAGE_SOAK
			// todo if temp not reached in time: error -> stop process
			break;
			case REFLOW_STAGE_SOAK:
			// todo calc setpoint depending on time
			pid_result = pid_controller(p_selected_profile->soakTemp, average_temp, &pid);
			// todo if temp and time reached: pid init with new values and set reflow_stage to REFLOW_STAGE_REFLOW
			// todo if temp not reached in time: error -> stop process
			break;
			case REFLOW_STAGE_REFLOW:
			// todo calc setpoint depending on time
			pid_result = pid_controller(p_selected_profile->peakTemp - 5, average_temp, &pid);
			// todo
			break;
			case REFLOW_STAGE_COOLDOWN:
			break;
		}
		if (pid_result <=0) {
			switch_heater_1(false);
			switch_heater_2(false);
		}
		else
		{
			switch_heater_1(true);
			switch_heater_2(true);
		}
	}
}

void ui_update(const Profile_t* profile)
{
	const uint8_t px_per_char = sizeof(FONT[0]);
	const uint8_t char_per_line = DISPLAY_WIDTH / px_per_char;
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

		if (do_zero_cross_measurement == false) {
			snprintf(line, char_per_line, "ZC ticks: %3.2f", ticks_for_half_sinus_wave);
			lcd_gotoxy(0, 1);
			lcd_puts(line);
		}
		
		LED_SWITCH_2_PORT &= ~(1<<LED_SWITCH_2_PIN);	// switch green led off
		LED_SWITCH_3_PORT &= ~(1<<LED_SWITCH_3_PIN);	// switch red led off

		for (uint8_t i = 0; i < PROFILE_CNT; i++) {
			lcd_gotoxy(0, 2+i);
			
			strncpy_P(tmp, (PGM_P)pgm_read_word(&(profile_names[i])), char_per_line+1);
			
			if (i == selected_profile_idx) {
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
		strncpy_P(tmp, (PGM_P)pgm_read_word(&(profile_names[selected_profile_idx])), char_per_line+1);
		snprintf(line, char_per_line, "Profile:  %s", tmp);
		lcd_puts(line);
		lcd_gotoxy(0, 4);
		lcd_puts("Starten?");
		break;
		case STATE_REFLOW_STARTED:
		LED_SWITCH_2_PORT |= (1<<LED_SWITCH_2_PIN);	// switch green led on
		lcd_gotoxy(0, 1);
		strncpy_P(tmp, (PGM_P)pgm_read_word(&(profile_names[selected_profile_idx])), char_per_line+1);
		strncpy_P(stage_name, (PGM_P)pgm_read_word(&(reflow_stage_names[reflow_stage])), char_per_line+1);
		snprintf(line, char_per_line, "%s %s", stage_name, tmp);
		lcd_puts(line);
		lcd_gotoxy(0, 2);
		// todo: use real target temp
		snprintf(line, char_per_line, "Tgt %dC P %d", profile->soakTemp, pid_result);
		lcd_puts(line);
		lcd_gotoxy(0, 3);
		snprintf(line, char_per_line, "T1: %5.1fC T2: %5.1fC", temp_measurements[temp_measurements_cnt-1][0], temp_measurements[temp_measurements_cnt-1][1]);
		lcd_puts(line);
		lcd_gotoxy(0, 4);
		snprintf(line, char_per_line, "H1: %s H2: %s F: %s", heater1_on ? "1":"0", heater2_on ? "1":"0", fan_on ? "1":"0");
		lcd_puts(line);
		lcd_gotoxy(0, 5);
		{
			uint8_t minutes_running = total_seconds_count / 60;
			uint8_t seconds_running = total_seconds_count - minutes_running * 60;
			if (seconds_running > 59) {
				seconds_running = 59;
			}

			int16_t seconds_remaining = seconds_duration - total_seconds_count;
			if (seconds_remaining < 0) {
				seconds_remaining = 0;
			}
			uint8_t minutes_left = seconds_remaining / 60;
			uint8_t seconds_left = seconds_remaining - minutes_left * 60;
			if (seconds_left > 59) {
				seconds_left = 59;
			}
			snprintf(line, char_per_line, "t: %02d:%02d left: %02d:%02d", minutes_running, seconds_running, minutes_left, seconds_left);
		}
		lcd_puts(line);
		lcd_gotoxy(0, 6);
		{
			float diff_temp = (temp_measurements[temp_measurements_cnt-1][0] + temp_measurements[temp_measurements_cnt-1][1]) / 2 - target_temp;
			snprintf(line, char_per_line, "Tdiff: %5.1fC  ", diff_temp);
		}
		lcd_puts(line);
		lcd_gotoxy(0, 7);
		snprintf(line, char_per_line, "D %4.1fC/s %4.1fC/s", prev_temps[0][0] - prev_temps[1][0], prev_temps[0][1] - prev_temps[1][1]);
		lcd_puts(line);

		break;
		case STATE_REFLOW_CANCEL_CONFIRMATION:
		lcd_gotoxy(0, 3);
		lcd_puts("Reflow abbrechen?");
		break;
		case STATE_REFLOW_CANCELED:
		LED_SWITCH_2_PORT &= ~(1<<LED_SWITCH_2_PIN);	// switch green led off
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
		case STATE_REFLOW_ERROR:
		LED_SWITCH_2_PORT &= ~(1<<LED_SWITCH_2_PIN);	// switch green led off
		LED_SWITCH_3_PORT |= (1<<LED_SWITCH_3_PIN);	// switch red led on
		lcd_gotoxy(0, 3);
		lcd_puts("Reflow Fehler");
		lcd_gotoxy(0, 5);
		lcd_puts("OK => Anfang");
		break;
	}
}

void update_state_for_ok(const Profile_t* profile)
{
	switch(state) {
		case STATE_START:
		state = STATE_PROFILE_SELECTED;
		break;
		case STATE_PROFILE_SELECTED:
		// => start reflow process

		ticks_count = 0;
		total_seconds_count = 0;
		for (uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
			prev_temps[0][i] = 0.0;
			prev_temps[1][i] = 0.0;
		}

		seconds_duration = profile->soakDuration + (profile->peakTemp - 5 - profile->soakTemp) / profile->rampUpRate + profile->peakDuration + (profile->peakTemp - 20) / profile->rampDownRate;
		reflow_stage = REFLOW_STAGE_PREHEAT;
		target_temp = profile->soakTemp;
		pid_init(PID_KP_PREHEAT, PID_KI_PREHEAT, PID_KD_PREHEAT, &pid);
		pid_reset_integrator(&pid);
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
			if (selected_profile_idx >= (PROFILE_CNT - 1)) {
				selected_profile_idx = 0;
			}
			else
			{
				selected_profile_idx++;
			}
		}
		else
		{
			if (selected_profile_idx == 0) {
				selected_profile_idx = PROFILE_CNT - 1;
			}
			else
			{
				selected_profile_idx--;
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


ISR(INT0_vect)
{
	if (do_zero_cross_measurement) {
		if (zero_cross_measurement_cnt < zero_cross_measurements) {
			zero_cross_measurement_cnt++;
		}
		if (zero_cross_measurement_cnt >= zero_cross_measurements) {
			ticks_for_half_sinus_wave = (float)zero_cross_ticks / (float)zero_cross_measurement_cnt;
			do_zero_cross_measurement = false;
			zero_cross_measurement_cnt = 0;
		}
	}
	else
	{
		zero_cross_ticks = 0;
	}
}

ISR(TIMER0_COMP_vect)
{
	rotary_encoder_check();

	timer_cnt++;
	zero_cross_ticks++;
	
	ticks_count++;
	if (ticks_count > ticks_per_second) {
		total_seconds_count++;
		ticks_count = 0;
		
		for (uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
			prev_temps[1][i] = prev_temps[0][i];	// move the latest to the older value
			prev_temps[0][i] = 0;	// start calculating a new avg temp based on the last n measurements
			for(uint8_t j = 0; j < temp_measurements_cnt; j++) {
				prev_temps[0][i] += temp_measurements[j][i];
			}
			prev_temps[0][i] = prev_temps[0][i] / temp_measurements_cnt;
		}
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


void switch_heater_1(bool on)
{
	if (on)
	{
		OUT_1_PORT |= (1<<OUT_1_PIN);
	}
	else
	{
		OUT_1_PORT &= ~(1<<OUT_1_PIN);
	}
	heater1_on = on;
}

void switch_heater_2(bool on)
{
	if (on)
	{
		OUT_2_PORT |= (1<<OUT_2_PIN);
	}
	else
	{
		OUT_2_PORT &= ~(1<<OUT_2_PIN);
	}
	heater2_on = on;
}

void switch_fan(bool on)
{
	if (on)
	{
		OUT_3_PORT |= (1<<OUT_3_PIN);
	}
	else
	{
		OUT_3_PORT &= ~(1<<OUT_3_PIN);
	}
	fan_on = on;
}

void read_temperature(void)
{
	if (temp_measurements_cnt < TEMP_MEASUREMENTS) {
		temp_measurements_cnt++;
	}
	else
	{
		for (uint8_t i= 0; i < TEMP_SENSORS_CNT; i++)
		{
			for (uint8_t j = 1; j < temp_measurements_cnt; j++) {
				temp_measurements[j-1][i] = temp_measurements[j][i];
			}
		}
	}
	for (uint8_t i= 0; i < TEMP_SENSORS_CNT; i++)
	{
		// todo replace by real sensor readings
		float r = rand() / (float)RAND_MAX;
		float t = temp_measurements[temp_measurements_cnt-2][i] + r;

		temp_measurements[temp_measurements_cnt-1][i] = t;
	}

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

void check_switch_rotary_encoder(const Profile_t* profile)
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

	bool sw_1_active = (SWITCH_3_READ & (1<<SWITCH_3_PIN)) == 0;	// low active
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
			LED_READY_PORT &= ~(1<<LED_READY_PIN);
			on = false;
		}
		else
		{
			LED_READY_PORT |= (1<<LED_READY_PIN);
			on = true;
		}
	}
	else
	{
		led_counter++;
	}
}
