/*
* pid.h
*
* Created: 14.06.2020 08:39:55
*  Author: AVR221
*/
#ifndef PID_H_
#define PID_H_

#include "stdint.h"

#define SCALING_FACTOR  10

typedef struct PID_DATA {
	int16_t lastProcessValue;
	int32_t sumError;
	int16_t P_Factor;
	int16_t I_Factor;
	int16_t D_Factor;
	int32_t maxError;
	int32_t maxSumError;
} pidData_t;

// Maximum value of variables
#define MAX_INT         INT16_MAX
#define MAX_LONG        INT32_MAX
//#define MAX_I_TERM      (MAX_LONG / 2)
#define MAX_I_TERM      (MAX_INT / 2)


void pid_init(int16_t p_factor, int16_t i_factor, int16_t d_factor, struct PID_DATA *pid);
int16_t pid_controller(int16_t setPoint, int16_t processValue, struct PID_DATA *pid_st);
void pid_reset_integrator(pidData_t *pid_st);

#endif /* PID_H_ */