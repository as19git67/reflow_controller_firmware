/*
* main.h
*
* Created: 12.06.2020 18:26:36
*  Author: anton
*/


#ifndef MAIN_H_
#define MAIN_H_

#define PHASE_A     (ROTARY_ENC_A_READ & 1<<ROTARY_ENC_A_PIN)
#define PHASE_B     (ROTARY_ENC_B_READ & 1<<ROTARY_ENC_B_PIN)

// ***** PID PARAMETERS *****
// ***** PRE-HEAT STAGE *****
#define PID_KP_PREHEAT 100
#define PID_KI_PREHEAT 0.025
#define PID_KD_PREHEAT 20

// ***** SOAKING STAGE *****
#define PID_KP_SOAK 300
#define PID_KI_SOAK 0.05
#define PID_KD_SOAK 250

// ***** REFLOW STAGE *****
#define PID_KP_REFLOW 300
#define PID_KI_REFLOW 0.05
#define PID_KD_REFLOW 350

#define PID_SAMPLE_TIME_MS 2000

#define STATE_START				0
#define STATE_PROFILE_SELECTED	1
#define STATE_REFLOW_STARTED	2
#define STATE_REFLOW_CANCEL_CONFIRMATION 3
#define STATE_REFLOW_CANCELED	4
#define STATE_REFLOW_FINISHED	5
#define STATE_REFLOW_ERROR		6

#define REFLOW_STAGE_PREHEAT	0
#define REFLOW_STAGE_SOAK		1
#define REFLOW_STAGE_REFLOW		2
#define REFLOW_STAGE_COOLDOWN	3

#define TEMP_SENSORS_CNT		2
#define TEMP_MEASUREMENTS		10

typedef struct profileValues_s {
	int16_t soakTemp;
	int16_t soakDuration;
	int16_t peakTemp;
	int16_t peakDuration;
	double  rampUpRate;
	double  rampDownRate;
} Profile_t;


void tmr_init(void);
void init_state(void);
void rotary_encoder_check(void);
void check_switch_cancel(void);
void check_switch_rotary_encoder(const Profile_t* profile);
void blink_led(void);
void read_temperature(void);

void update_pid(void);
void ui_update(const Profile_t* profile);
void update_state_for_ok(const Profile_t* profile);
void update_state_for_cancel(void);
void update_state_for_rotary(bool forward);
void switch_heater_1(bool on);
void switch_heater_2(bool on);
void switch_fan(bool on);

#endif /* MAIN_H_ */