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
#include <avr/wdt.h>

#include "main.h"
#include "spi.h"
#include "lcd.h"
#include "font.h"
#include "pid.h"
#include "max31855.h"
#include <util/setbaud.h>

volatile uint8_t timer_cnt;


volatile uint8_t state;

volatile uint8_t selected_profile_idx;
float target_temp;
bool heater1_on;
bool heater2_on;
bool fan_on;

#define PROFILE_CNT 6

const char profile_name_0[] PROGMEM = "Bleifrei";
const char profile_name_1[] PROGMEM = "Bleihaltig";
const char profile_name_2[] PROGMEM = "Nachlöten";
const char profile_name_3[] PROGMEM = "Pizza";
const char profile_name_4[] PROGMEM = "Test";
const char profile_name_5[] PROGMEM = "Toast";

PGM_P const profile_names[] PROGMEM = { profile_name_0, profile_name_1, profile_name_2, profile_name_3, profile_name_4, profile_name_5 };


const Profile_t profile_0 = { .flowTemp = 217, .preheatTemp = 135, .preheatMaxDuration = (135 - 20) / 0.5, .soakTemp = 180, .soakDuration = 110, .rampUpRate = 3.0, .peakTemp = 240, .peakDuration = 10, .rampDownRate = 5.0 };
const Profile_t profile_1 = { .flowTemp = 183, .preheatTemp = 125, .preheatMaxDuration = (125 - 20) / 0.5, .soakTemp = 140, .soakDuration = 110, .rampUpRate = 3.0, .peakTemp = 230, .peakDuration = 20, .rampDownRate = 5.0 };
// rework with SnPb solder on boards already assembled lead-free: peak must stay well below 217 degrees (SAC305 melting point)
const Profile_t profile_2 = { .flowTemp = 183, .preheatTemp = 125, .preheatMaxDuration = (125 - 20) / 0.5, .soakTemp = 150, .soakDuration =  90, .rampUpRate = 3.0, .peakTemp = 205, .peakDuration = 15, .rampDownRate = 5.0 };
const Profile_t profile_3 = { .flowTemp = 180, .preheatTemp = 190, .preheatMaxDuration = (190 - 20) / 0.5, .soakTemp = 200, .soakDuration =  10, .rampUpRate = 5.0, .peakTemp = 240, .peakDuration = 600, .rampDownRate = 3.0 };
const Profile_t profile_4 = { .flowTemp = 180, .preheatTemp = 25, .preheatMaxDuration = (25 - 20) / 0.1, .soakTemp = 240, .soakDuration =  8*60, .rampUpRate = 5.0, .peakTemp = 240, .peakDuration = 1, .rampDownRate = 3.0 };
const Profile_t profile_5 = { .flowTemp = 180, .preheatTemp = 175, .preheatMaxDuration = (175 - 20) / 0.5, .soakTemp = 180, .soakDuration =  10, .rampUpRate = 5.0, .peakTemp = 180, .peakDuration = 360, .rampDownRate = 3.0 };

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
const uint16_t zero_cross_measurements = 500;
volatile uint16_t zero_cross_measurement_cnt = 0;

const uint16_t ticks_per_second = 1000;
static uint16_t power_ticks_cnt = 0;
static uint16_t ticks_count = 0;
static uint16_t pid_sample_ticks_count = 0;
static uint16_t total_seconds_count = 0;
static uint16_t reflow_stage_seconds_count = 0;
static uint16_t seconds_duration = 0;
static uint8_t seconds_over_flow = 0;
static uint16_t last_seconds_at_peak = 0;	// total seconds when peak temperature window was last seen (or reflow stage was entered)

float temp_measurements[TEMP_MEASUREMENTS][TEMP_SENSORS_CNT];
uint8_t temp_measurements_cnt = 0;

// avg temps for each sensor measured at the last second and one second before
float prev_temps[2][TEMP_SENSORS_CNT];

volatile uint8_t temp_reading_error_count[TEMP_SENSORS_CNT];
volatile uint8_t reflow_abort_reason = no_error;

bool uart_str_complete = false;
uint8_t uart_str_count = 0;
char uart_string[UART_MAXSTRLEN + 1] = "";

int main (void)
{
	const Profile_t profiles[] = { profile_0, profile_1, profile_2, profile_3, profile_4, profile_5 };

	timer_cnt = 0;
	
	board_init();
	spi_master_init();
	
	tmr_init();
	init_uart();

	//MCUCSR |= (1<<ISC2);
	//GICR |= (1<<INT2);                 // Enable external interrupt INT2
	MCUCR |= (1<<ISC01);
	MCUCR &= ~(1<<ISC00);
	GICR |= (1<<INT0);                 // Enable external interrupt INT0	(zero cross)

	lcd_init(LCD_DISP_ON);
	
	init_state();
	
	wdt_enable(WDTO_2S);

	while(true) {
		p_selected_profile = &profiles[selected_profile_idx];
		
		if ((state == STATE_REFLOW_STARTED || state == STATE_REFLOW_CANCEL_ASK_CONFIRMATION) && total_seconds_count > MAX_SECONDS_HEAT) {
			abort_reflow(overtime);
		}
		
		if (timer_cnt >= 50) // number of ms
		{
			timer_cnt = 0;

			// check switches
			check_switch_rotary_encoder();
			check_switch_2();
			check_switch_3();
			
			blink_led();
			blink_alert();
			
			read_temperature();

			for (uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
				if (temp_reading_error_count[i] > MAX_TEMP_READING_ERRORS) {
					// todo: in case reflow phase is almost finished, finish without temp measurements (switch heater off)
					abort_reflow(temp_measurement_failure);
					break;
				}
			}
			
			// update ui depending on state and values
			update_ui();
		}

		static uint8_t cli_state = cli_idle;
		
		if (uart_str_complete == true)
		{
			switch(cli_state)
			{
				case cli_idle:
				if (strncmp(uart_string, "start", 5) == 0)
				{
					if (strnlen(uart_string, UART_MAXSTRLEN) > 5)
					{
						char* s = uart_string + 5 * sizeof(char);
						uint8_t idx = atoi(s);
						if (idx > 0 && idx <= PROFILE_CNT) {
							selected_profile_idx = idx - 1;
							p_selected_profile = &profiles[selected_profile_idx];	// used by goto_stage_preheat
							goto_stage_preheat();
						}
					}
				}
				else
				{
					if (strncmp(uart_string, "stop", UART_MAXSTRLEN) == 0 || (strncmp(uart_string, "abort", UART_MAXSTRLEN) == 0))
					{
						abort_reflow(user_canceled);
					}
				}
				break;
			}
			uart_str_complete = false;	// start receiving again
		}


		wdt_reset();
		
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
	power_ticks_cnt++;
	ticks_count++;
	
	if (ticks_count > ticks_per_second) {
		ticks_count = 0;
		total_seconds_count++;
		seconds_over_flow++;
		reflow_stage_seconds_count++;
		power_ticks_cnt = 0;
		
		for (uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
			prev_temps[1][i] = prev_temps[0][i];	// move the latest to the older value
			prev_temps[0][i] = 0;	// start calculating a new avg temp based on the last n measurements
			for(uint8_t j = 0; j < temp_measurements_cnt; j++) {
				prev_temps[0][i] += temp_measurements[j][i];
			}
			prev_temps[0][i] = prev_temps[0][i] / temp_measurements_cnt;
		}
		
		// print values at serial
		char line[100];
		snprintf(line, sizeof(line), "%d;%0.1f;%0.1f;%0.1f;%d\n", total_seconds_count, target_temp, prev_temps[0][0], prev_temps[0][1], pid_result);
		uart_puts(line);

	}

	pid_sample_ticks_count++;
	if (pid_sample_ticks_count > PID_SAMPLE_TIME_MS) {
		pid_sample_ticks_count = 0;
		update_pid();	// calc pid control value and switch heaters on for calc amount of time from period
	}
	
	if ((state != STATE_REFLOW_STARTED && state != STATE_REFLOW_CANCEL_ASK_CONFIRMATION) || total_seconds_count > MAX_SECONDS_HEAT)
	{
		// set result to 0 to keep heaters off if not reflow state or already running too long
		pid_result = 0;
	}

	// do this every tick!
	// switch heater on / off depending on needed energy
	if (pid_result <=0) {
		switch_heater_1(false);
		switch_heater_2(false);
	}
	else
	{
		// switch heater on, if in the current second there are ticks left
		if (power_ticks_cnt < pid_result)
		{
			switch_heater_1(true);
			switch_heater_2(true);
		}
		else
		{
			switch_heater_1(false);
			switch_heater_2(false);
		}
	}
	
}

ISR(USART_RXC_vect)
{
	unsigned char nextChar;

	nextChar = UDR;	// read receive buffer
	
	if (uart_str_complete == false) {

		if (nextChar != '\n' && nextChar != '\r' && uart_str_count < UART_MAXSTRLEN)
		{
			uart_string[uart_str_count] = nextChar;
			uart_str_count++;
		}
		else
		{
			uart_string[uart_str_count] = '\0';
			uart_str_count = 0;
			uart_str_complete = true;
		}
	}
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
		temp_reading_error_count[i] = 0;
	}
}

void abort_reflow(uint8_t reason_code)
{
	reflow_abort_reason = reason_code;
	if (reason_code == user_canceled)
	{
		state = STATE_REFLOW_CANCELED;
	}
	else
	{
		// abort reflow due to an error
		state = STATE_REFLOW_ERROR;
	}
	switch_heater_1(false);
	switch_heater_2(false);
	switch_fan(true);
	pid_result = 0;
	target_temp = 0;
}

void goto_stage_preheat()
{
	reflow_abort_reason = no_error;	// forget error of previous run
	state = STATE_REFLOW_STARTED;

	ticks_count = 0;
	total_seconds_count = 0;
	seconds_over_flow = 0;
	
	for (uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
		prev_temps[0][i] = 0.0;
		prev_temps[1][i] = 0.0;
		temp_reading_error_count[i] = 0;
	}


	reflow_stage = REFLOW_STAGE_PREHEAT;
	reflow_stage_seconds_count = 0;
	seconds_duration = p_selected_profile->preheatMaxDuration;
	target_temp =  p_selected_profile->preheatTemp;
	pid_init(PID_KP_PREHEAT, PID_KI_PREHEAT, PID_KD_PREHEAT, &pid);
	pid_reset_integrator(&pid);
	pid_sample_ticks_count = 0;
	switch_fan(true);
}

void goto_stage_soak()
{
	reflow_stage = REFLOW_STAGE_SOAK;
	reflow_stage_seconds_count = 0;
	seconds_duration = p_selected_profile->soakDuration;
	target_temp = p_selected_profile->soakTemp;
	pid_init(PID_KP_SOAK, PID_KI_SOAK, PID_KD_SOAK, &pid);
	pid_reset_integrator(&pid);
	pid_sample_ticks_count = 0;
}

void goto_stage_reflow()
{
	reflow_stage = REFLOW_STAGE_REFLOW;
	reflow_stage_seconds_count = 0;
	last_seconds_at_peak = total_seconds_count;
	target_temp = p_selected_profile->peakTemp;
	seconds_duration = (target_temp - p_selected_profile->soakTemp) / p_selected_profile->rampUpRate + p_selected_profile->peakDuration;
	pid_init(PID_KP_REFLOW, PID_KI_REFLOW, PID_KD_REFLOW, &pid);
	pid_reset_integrator(&pid);
	pid_sample_ticks_count = 0;
}

void goto_stage_cooldown()
{
	reflow_stage = REFLOW_STAGE_COOLDOWN;
	reflow_stage_seconds_count = 0;
	target_temp = COOLDOWN_FINAL_TEMP;
	seconds_duration = (p_selected_profile->peakTemp - target_temp) / p_selected_profile->rampDownRate;
	pid_init(PID_KP_SOAK, PID_KI_SOAK, PID_KD_SOAK, &pid);
	pid_reset_integrator(&pid);
	pid_sample_ticks_count = 0;
}

void update_pid()
{
	if (temp_measurements_cnt > 0) {
		
		float temperature = 0.0;
		for(uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
			float sum = 0.0;
			for (uint8_t j = 0; j < temp_measurements_cnt; j++)
			{
				sum = sum + temp_measurements[j][i];
			}
			float t = sum / temp_measurements_cnt;
			
			// take maximum temperature
			if (t > temperature) {
				temperature = t;
			}
		}
		
		pid_result = pid_controller(target_temp, temperature, &pid);

		// don't evaluate the heating stages if no reflow is running
		if (state != STATE_REFLOW_STARTED && state != STATE_REFLOW_CANCEL_ASK_CONFIRMATION && reflow_stage != REFLOW_STAGE_COOLDOWN) {
			return;
		}

		switch(reflow_stage) {
			case REFLOW_STAGE_PREHEAT:
			if (temperature >= (p_selected_profile->preheatTemp)) {
				goto_stage_soak();
			}
			if (reflow_stage_seconds_count > (p_selected_profile->preheatMaxDuration)) {
				abort_reflow(temp_low_after_duration);
			}
			// todo if temp not reached in time: error -> stop process
			break;
			case REFLOW_STAGE_SOAK:
			if (temperature < p_selected_profile->preheatTemp / 2) {
				// was already at preheatTemp => sensors can't be right
				abort_reflow(temp_implausible);
				break;
			}
			if (reflow_stage_seconds_count > p_selected_profile->soakDuration && temperature >= (p_selected_profile->soakTemp-3))
			{
				goto_stage_reflow();
			}
			else
			{
				if (reflow_stage_seconds_count > p_selected_profile->soakDuration * 2) {
					abort_reflow(temp_low_after_duration);
				}
			}
			break;
			case REFLOW_STAGE_REFLOW:
			if (temperature < p_selected_profile->soakTemp / 2) {
				// was already at soakTemp => sensors can't be right
				abort_reflow(temp_implausible);
				break;
			}
			if (temperature >= p_selected_profile->peakTemp - 7) {
				last_seconds_at_peak = total_seconds_count;
			}
			else if (total_seconds_count - last_seconds_at_peak > MAX_SECONDS_BELOW_PEAK) {
				abort_reflow(temp_low_after_duration);
				break;
			}
			if (temperature < p_selected_profile->flowTemp) {
				seconds_over_flow = 0;
			}
			if (seconds_over_flow > MAX_SECONDS_IN_FLOW_TEMP) {
				goto_stage_cooldown();
				break;
			}
			if (temperature < p_selected_profile->peakTemp - 7)
			{
				reflow_stage_seconds_count = 0;
			}
			else
			{
				if ( reflow_stage_seconds_count > p_selected_profile->peakDuration) {
					goto_stage_cooldown();
				}
			}
			break;
			case REFLOW_STAGE_COOLDOWN:
			
			if (temperature <= COOLDOWN_FINAL_TEMP) {
				switch_heater_1(false);
				switch_heater_2(false);
				switch_fan(false);
				target_temp = 0;
				if (state == STATE_REFLOW_STARTED || state == STATE_REFLOW_CANCEL_ASK_CONFIRMATION) 
				{
					state = STATE_REFLOW_FINISHED;					
				}
			}
			break;
		}
	}
	else
	{
		switch_heater_1(false);
		switch_heater_2(false);
		switch_fan(false);
	}
}

void update_ui()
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
		
		switch(state)
		{
			case STATE_REFLOW_STARTED:
			break;
			default:
			lcd_puts("A.S. REFLOW Maschine");
		}

		last_state = state;
	}
	
	if (heater1_on || heater2_on) {
		LED_SWITCH_2_PORT |= (1<<LED_SWITCH_2_PIN);	// switch green led on
	}
	else
	{
		LED_SWITCH_2_PORT &= ~(1<<LED_SWITCH_2_PIN);	// switch green led off
	}
	switch(state) {
		case STATE_START:

		//if (do_zero_cross_measurement == false) {
		//snprintf(line, char_per_line, "ZC ticks: %3.2f", ticks_for_half_sinus_wave);
		//lcd_gotoxy(0, 1);
		//lcd_puts(line);
		//}
		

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
		// Profile name and current reflow stage
		lcd_gotoxy(0, 0);
		strncpy_P(tmp, (PGM_P)pgm_read_word(&(profile_names[selected_profile_idx])), char_per_line+1);
		strncpy_P(stage_name, (PGM_P)pgm_read_word(&(reflow_stage_names[reflow_stage])), char_per_line+1);
		snprintf(line, char_per_line, "%s: %s         ", tmp, stage_name);
		lcd_puts(line);
		
		// Target and current temperatures
		lcd_gotoxy(0, 2);
		lcd_puts("T: Soll   Ist1  Ist2");
		lcd_gotoxy(0, 3);
		//		snprintf(line, char_per_line, "  %5.1f  %5d %5d", target_temp, (int)(temp_measurements[temp_measurements_cnt-1][0]+0.5), (int)(temp_measurements[temp_measurements_cnt-1][1]+0.5));
		snprintf(line, char_per_line, "  %5.1f  %5d %5d", target_temp, (int)(prev_temps[0][0]+0.5), (int)(prev_temps[0][1]+0.5));
		lcd_puts(line);
		
		// temp increase / decrease per second
		lcd_gotoxy(0, 4);
		snprintf(line, char_per_line, "    dT/s: %4.1f  %4.1f", prev_temps[0][0] - prev_temps[1][0], prev_temps[0][1] - prev_temps[1][1]);
		lcd_puts(line);
		
		// todo: remove
		lcd_gotoxy(0, 5);
		snprintf(line, char_per_line, "PID: %6d", pid_result);
		lcd_puts(line);


		// duration
		lcd_gotoxy(0, 6);
		{
			uint8_t minutes_running = reflow_stage_seconds_count / 60;
			uint8_t seconds_running = reflow_stage_seconds_count - minutes_running * 60;
			if (seconds_running > 59) {
				seconds_running = 59;
			}

			int16_t seconds_remaining = seconds_duration - reflow_stage_seconds_count;
			if (seconds_remaining < 0) {
				seconds_remaining = 0;
			}
			uint8_t minutes_left = seconds_remaining / 60;
			uint8_t seconds_left = seconds_remaining - minutes_left * 60;
			if (seconds_left > 59) {
				seconds_left = 59;
			}
			snprintf(line, char_per_line, "t: %02d:%02d left: %02d:%02d", minutes_running, seconds_running, minutes_left, seconds_left);
			lcd_puts(line);
		}
		break;
		case STATE_REFLOW_CANCEL_ASK_CONFIRMATION:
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
		case STATE_REFLOW_ERROR:
		lcd_gotoxy(0, 2);
		lcd_puts("Reflow Fehler:");
		uint8_t lineIdx = 3;
		switch(reflow_abort_reason)
		{
			case temp_measurement_failure:
			for (uint8_t i = 0; i < TEMP_SENSORS_CNT; i++) {
				if (temp_reading_error_count[i] > MAX_TEMP_READING_ERRORS) {
					lcd_gotoxy(0, lineIdx);
					snprintf(line, char_per_line, "Fehler Temp. Sens %d", i+1);
					lcd_puts(line);
					lineIdx++;
				}
			}
			break;
			case temp_low_after_duration:
			lcd_gotoxy(0, ++lineIdx);
			lcd_puts("T nicht erreicht");
			break;
			case no_error:
			lcd_gotoxy(0, ++lineIdx);
			lcd_puts("kein Fehler");
			break;
			case user_canceled:
			lcd_gotoxy(0, ++lineIdx);
			lcd_puts("Benutzerabbruch");
			break;
			case max_temp:
			lcd_gotoxy(0, ++lineIdx);
			lcd_puts("Max. T überschritten");
			break;
			case temp_implausible:
			lcd_gotoxy(0, ++lineIdx);
			lcd_puts("T unplausibel");
			break;
			case overtime:
			lcd_gotoxy(0, ++lineIdx);
			lcd_puts("Max. Dauer überschritten");
			break;
			default:
			lcd_gotoxy(0, ++lineIdx);
			lcd_puts("Unbekannter Grund");
		}
		lcd_gotoxy(0, 6);
		lcd_puts("OK => Anfang");
		break;
	}
}

void goto_state_start()
{
	reflow_abort_reason = no_error;
	state = STATE_START;
	pid_result = 0;
	switch_heater_1(false);
	switch_heater_2(false);
	switch_fan(false);
}

void update_state_for_ok()
{
	switch(state) {
		case STATE_START:
		state = STATE_PROFILE_SELECTED;
		break;
		case STATE_PROFILE_SELECTED:
		// => start reflow process
		goto_stage_preheat();
		break;
		case STATE_REFLOW_STARTED:
		state = STATE_REFLOW_CANCEL_ASK_CONFIRMATION;
		break;
		case STATE_REFLOW_CANCEL_ASK_CONFIRMATION:
		abort_reflow(user_canceled);
		break;
		case STATE_REFLOW_CANCELED:
		goto_state_start();
		break;
		case STATE_REFLOW_FINISHED:
		goto_state_start();
		break;
		case STATE_REFLOW_ERROR:
		goto_state_start();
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
		state = STATE_REFLOW_CANCEL_ASK_CONFIRMATION;
		break;
		case STATE_REFLOW_CANCEL_ASK_CONFIRMATION:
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
		case STATE_REFLOW_CANCEL_ASK_CONFIRMATION:
		break;
		case STATE_REFLOW_CANCELED:
		break;
		case STATE_REFLOW_FINISHED:
		break;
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
	// allow switching on the heater only in these two states and if max time not exceeded
	if ((state != STATE_REFLOW_STARTED && state != STATE_REFLOW_CANCEL_ASK_CONFIRMATION) || total_seconds_count > MAX_SECONDS_HEAT)
	{
		on = false;
	}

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
	// allow switching on the heater only in these two states and if max time not exceeded
	if ((state != STATE_REFLOW_STARTED && state != STATE_REFLOW_CANCEL_ASK_CONFIRMATION) || total_seconds_count > MAX_SECONDS_HEAT)
	{
		on = false;
	}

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
		float t;
		MAX31855_t max31855 = max31855_read(i);
		if (max31855.have_error)
		{
			temp_reading_error_count[i]++;
			t = temp_measurements[temp_measurements_cnt-2][i];	// duplicate previous reading
		}
		else
		{
			temp_reading_error_count[i] = 0;	// reset counter if reading was ok
			t = max31855.temp;
		}
		temp_measurements[temp_measurements_cnt-1][i] = t;
		
		if (t > MAX_TEMP)
		{
			abort_reflow(max_temp);
		}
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

void check_switch_rotary_encoder()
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
}

// check SW2 (left switch with green LED)
void check_switch_2()
{
	static uint8_t switch_counter = 0;
	static bool switch_off = true;

	bool sw_active = (SWITCH_2_READ & (1<<SWITCH_2_PIN)) == 0;	// low active
	if (sw_active) {
		if (switch_counter < 2) {
			switch_counter++;
		}
		else
		{
			// ok switch pressed
			if (switch_off) {
				switch_off = false;
				update_state_for_ok();
			}
		}
	}
	else
	{
		if (switch_counter == 2) {	// if pressed was recognized
			switch_off = true;
		}
		switch_counter = 0;
	}
}

// check SW2 (right switch with red LED)
void check_switch_3()
{
	static uint8_t switch_counter = 0;
	static bool switch_off = true;

	bool sw_active = (SWITCH_3_READ & (1<<SWITCH_3_PIN)) == 0;	// low active
	if (sw_active) {
		if (switch_counter < 2) {
			switch_counter++;
		}
		else
		{
			// cancel switch pressed
			if (switch_off) {
				switch_off = false;
				update_state_for_cancel();
			}
		}
	}
	else
	{
		if (switch_counter == 2) {	// if pressed was recognized
			switch_off = true;
		}
		switch_counter = 0;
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

void blink_alert()
{
	static 	uint8_t led_counter = 0;
	static bool on = true;

	if (reflow_abort_reason == no_error || reflow_abort_reason == user_canceled)
	{
		LED_SWITCH_3_PORT &= ~(1<<LED_SWITCH_3_PIN);
	}
	else
	{
		if (led_counter >= 10) {
			led_counter = 0;
			if (on) {
				LED_SWITCH_3_PORT &= ~(1<<LED_SWITCH_3_PIN);
				on = false;
			}
			else
			{
				LED_SWITCH_3_PORT |= (1<<LED_SWITCH_3_PIN);
				on = true;
			}
		}
		else
		{
			led_counter++;
		}
	}
}

void init_uart()
{
	UCSRB |= (1 << RXEN) | (1 << TXEN) | (1 << RXCIE);
	UCSRC |= (3 << UCSZ0);
	
	UBRRH = UBRRH_VALUE;
	UBRRL = UBRRL_VALUE;

	#if USE_2X
	/* U2X-Modus */
	UCSRA |= (1 << U2X);
	#else
	/* no U2X-Modus */
	UCSRA &= ~(1 << U2X);
	#endif
}

void uart_putc(unsigned char c)
{
	while (!(UCSRA & (1<<UDRE)))	// wait until tx is ready
	{
	}

	UDR = c;						// send the character
}

void uart_puts (char *s)
{
	while (*s)
	{
		uart_putc(*s);
		s++;
	}
}