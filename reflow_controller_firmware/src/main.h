/*
 * main.h
 *
 * Created: 12.06.2020 18:26:36
 *  Author: anton
 */ 


#ifndef MAIN_H_
#define MAIN_H_


#define STATE_START				0
#define STATE_PROFILE_SELECTED	1
#define STATE_REFLOW_STARTED	2
#define STATE_REFLOW_CANCEL_CONFIRMATION 3
#define STATE_REFLOW_CANCELED	4
#define STATE_REFLOW_FINISHED	5

void tmr_init(void);
void init_state(void);
void ui_update(void);

#endif /* MAIN_H_ */