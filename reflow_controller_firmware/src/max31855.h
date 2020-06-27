/*
 * max31855.h
 *
 * Created: 23.06.2020 15:55:54
 *  Author: anton
 */ 


#ifndef MAX31855_H_
#define MAX31855_H_


typedef struct max31855_data
{
	float temp;
	float ic_temp;
	bool short_circuited_vcc;
	bool short_circuited_gnd;
	bool open_circuit;
	bool have_error;
} MAX31855_t;

MAX31855_t max31855_read(uint8_t channel);

#endif /* MAX31855_H_ */