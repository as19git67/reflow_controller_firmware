/*
* main.h
*
* Created: 12.06.2020 18:26:36
*  Author: anton
*/


#ifndef MAIN_H_
#define MAIN_H_

#define BAUD 9600UL      // Baudrate

//#define UBRR_VAL ((F_CPU+BAUD*8)/(BAUD*16)-1)   // round smart
//#define BAUD_REAL (F_CPU/(16*(UBRR_VAL+1)))     // real baudrate
//#define BAUD_ERROR ((BAUD_REAL*1000)/BAUD)		// error in Promille, 1000 = no error
//
//#if ((BAUD_ERROR<990) || (BAUD_ERROR>1010))
//#error baudrate error bigger than 1%!
//#endif

#define PHASE_A     (ROTARY_ENC_A_READ & 1<<ROTARY_ENC_A_PIN)
#define PHASE_B     (ROTARY_ENC_B_READ & 1<<ROTARY_ENC_B_PIN)

#define COOLDOWN_FINAL_TEMP	35
#define MAX_SECONDS_IN_FLOW_TEMP	55
#define MAX_TEMP 250
// max time in seconds in the reflow stage below the peak temperature window before aborting
#define MAX_SECONDS_BELOW_PEAK	240

// max time in seconds the heater can be on before aborting
#define MAX_SECONDS_HEAT	(20*60)

// ***** PID PARAMETERS *****
// ***** PRE-HEAT STAGE *****
#define PID_KP_PREHEAT 1250
#define PID_KI_PREHEAT 0.5
//#define PID_KP_PREHEAT 0.02
//#define PID_KI_PREHEAT 50
#define PID_KD_PREHEAT 0

// ***** SOAKING STAGE *****
#define PID_KP_SOAK PID_KP_PREHEAT
#define PID_KI_SOAK PID_KI_PREHEAT
#define PID_KD_SOAK PID_KD_PREHEAT

// ***** REFLOW STAGE *****
#define PID_KP_REFLOW PID_KP_PREHEAT
#define PID_KI_REFLOW PID_KI_PREHEAT
#define PID_KD_REFLOW PID_KD_PREHEAT

#define PID_SAMPLE_TIME_MS 1000

#define STATE_START				0
#define STATE_PROFILE_SELECTED	1
#define STATE_REFLOW_STARTED	2
#define STATE_REFLOW_CANCEL_ASK_CONFIRMATION 3
#define STATE_REFLOW_CANCELED	4
#define STATE_REFLOW_FINISHED	5
#define STATE_REFLOW_ERROR		6

#define REFLOW_STAGE_PREHEAT	0
#define REFLOW_STAGE_SOAK		1
#define REFLOW_STAGE_REFLOW		2
#define REFLOW_STAGE_COOLDOWN	3

#define TEMP_SENSORS_CNT		2
#define TEMP_MEASUREMENTS		10

#define MAX_TEMP_READING_ERRORS 5

typedef struct profileValues_s {
	int16_t flowTemp;
	int16_t preheatTemp;
	int16_t preheatMaxDuration;
	int16_t soakTemp;
	int16_t soakDuration;
	int16_t peakTemp;
	int16_t peakDuration;
	double  rampUpRate;
	double  rampDownRate;
} Profile_t;

enum ERROR_REASONS
{
	no_error,
	user_canceled,
	temp_measurement_failure,
	temp_low_after_duration,
	overtime,
	max_temp,
	temp_implausible
};

enum CLI_STATES
{
	cli_idle,
};

#define UART_MAXSTRLEN 20

void tmr_init(void);
void init_state(void);
void init_uart(void);
void rotary_encoder_check(void);
void check_switch_2(void);
void check_switch_3(void);
void check_switch_rotary_encoder(void);
void blink_led(void);
void blink_alert(void);
void read_temperature(void);

void update_pid(void);
void update_ui(void);
void update_state_for_ok(void);
void update_state_for_cancel(void);
void update_state_for_rotary(bool forward);
void switch_heater_1(bool on);
void switch_heater_2(bool on);
void switch_fan(bool on);

void abort_reflow(uint8_t reason_code);
void goto_state_start(void);
void goto_stage_preheat(void);
void goto_stage_soak(void);
void goto_stage_reflow(void);
void goto_stage_cooldown(void);

void uart_putc(unsigned char c);
void uart_puts (char *s);

#endif /* MAIN_H_ */