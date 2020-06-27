/*
 * spi.h
 *
 * Created: 08.06.2020 16:11:28
 *  Author: anton
 */ 


#ifndef SPI_H_
#define SPI_H_

void spi_master_init(void);
uint8_t spi_master_transmit(uint8_t data);

#endif /* SPI_H_ */