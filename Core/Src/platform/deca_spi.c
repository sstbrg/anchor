/*! ----------------------------------------------------------------------------
 * @file    deca_spi.c
 * @brief   SPI access functions
 *
 * @attention
 *
 * Copyright 2015 (c) DecaWave Ltd, Dublin, Ireland.
 *
 * All rights reserved.
 *
 * @author DecaWave
 */
#include "main.h"
#include "../Inc/platform/deca_spi.h"
#include "stm32u5xx_hal_def.h"
#include "../Inc/decadriver/deca_device_api.h"
#include "../Inc/platform/port.h"

extern  SPI_HandleTypeDef hspi3;    /*clocked from 72MHz*/

/* Testing*/
struct dummytest{
	int Dummy;
	uint8_t header[8];
	int barrier;
} ;
struct dummytest test = {
		.Dummy = 0xdeadbeef,
		.header = {11,22,33,44,55,66,77,88},
		.barrier = 0xc0ffee
};
/* Testing*/

/****************************************************************************//**
 *
 *                              DW1000 SPI section
 *
 *******************************************************************************/
/*! ------------------------------------------------------------------------------------------------------------------
 * Function: openspi()
 *
 * Low level abstract function to open and initialise access to the SPI device.
 * returns 0 for success, or -1 for error
 */
int openspi(/*SPI_TypeDef* SPIx*/)
{
    return 0;
} // end openspi()

/*! ------------------------------------------------------------------------------------------------------------------
 * Function: closespi()
 *
 * Low level abstract function to close the the SPI device.
 * returns 0 for success, or -1 for error
 */
int closespi(void)
{
    return 0;
} // end closespi()

/*! ------------------------------------------------------------------------------------------------------------------
 * Function: writetospi()
 *
 * Low level abstract function to write to the SPI
 * Takes two separate byte buffers for write header and write data
 * returns 0 for success
 */
//#pragma GCC optimize ("O3")
int writetospi(uint16_t headerLength,
               const    uint8_t *headerBuffer,
               uint32_t bodyLength,
               const    uint8_t *bodyBuffer)
{
    decaIrqStatus_t  stat ;
    stat = decamutexon() ;

    while (HAL_SPI_GetState(&hspi3) != HAL_SPI_STATE_READY);

    HAL_GPIO_WritePin(DW_CS_GPIO_Port, DW_CS_Pin, GPIO_PIN_RESET);

    HAL_SPI_Transmit(&hspi3, (uint8_t *)&headerBuffer[0], headerLength, HAL_MAX_DELAY);//HAL_MAX_DELAY);    /* Send header in polling mode */
    HAL_SPI_Transmit(&hspi3, (uint8_t *)&bodyBuffer[0], bodyLength, HAL_MAX_DELAY);//HAL_MAX_DELAY);        /* Send data in polling mode */

    HAL_GPIO_WritePin(DW_CS_GPIO_Port, DW_CS_Pin, GPIO_PIN_SET);

    decamutexoff(stat);

    return 0;
} // end writetospi()


/*! ------------------------------------------------------------------------------------------------------------------
 * Function: readfromspi()
 *
 * Low level abstract function to read from the SPI
 * Takes two separate byte buffers for write header and read data
 * returns the offset into read buffer where first byte of read data may be found,
 * or returns 0
 */
//#pragma GCC optimize ("O3

unsigned int lr1;
unsigned int lr2;
unsigned int HeaderBuff;
unsigned int ReadBuff;

//#pragma GCC optimize ("O3")
int readfromspi(uint16 headerLength, const uint8 *headerBuffer, uint32 readlength, uint8 *readBuffer)
{

	/* Testing*/
	uint8_t * headBuf = test.header;
	__asm volatile ("MOV %0, LR" : "=r" (lr1));
	HeaderBuff = (uint32_t)headerBuffer;
	ReadBuff = (uint32_t)readBuffer;
	/* end  testing */
	if (((uint32_t)HeaderBuff < 0x20000000) || ((uint32_t)HeaderBuff > (0x20000000 + 2496*1024)) )
	{
		while (1);
	}
	if (((uint32_t)ReadBuff < 0x20000000) || ((uint32_t)ReadBuff > (0x20000000 + 2496*1024)) )
	{
		while (1);
	}
	if (((uint32_t)lr1 < 0x08000000) || ((uint32_t)lr1 > (0x08000000 + 4096*1024)) )
	{
		while (1);
	}

	//decaIrqStatus_t stat;
//	stat = decamutexon();

//	uint8_t headBuf[headerLength]; //make a copy
//	static uint8_t headBuf[3]; //make a copy

//		for (int i = 0; i < headerLength; ++i)
//		{
//			headBuf[i] = headerBuffer[i];
//		}
//
//		for (int i = 0; i < readlength; ++i)
//		{
//			readBuffer[i] = 0;
//		}
	if (headerLength <= sizeof(headBuf) && headerLength <= sizeof(headerBuffer)) {
	    memcpy(headBuf, headerBuffer, headerLength);
		}
	else {
		while(1){}
	}
	if (readBuffer != NULL && readlength > 0) {
	    memset(readBuffer, 0, readlength);
	}
	else {
		while(1){}
	}


	HAL_GPIO_WritePin(DW_CS_GPIO_Port, DW_CS_Pin, GPIO_PIN_RESET);

	HAL_SPI_Transmit(&hspi3, headBuf, headerLength, 5);

	while(HAL_SPI_GetState(&hspi3) == HAL_SPI_STATE_BUSY) {}

	HAL_SPI_Receive(&hspi3, readBuffer, readlength, 5);
	while(HAL_SPI_GetState(&hspi3) == HAL_SPI_STATE_BUSY) {}

	HAL_GPIO_WritePin(DW_CS_GPIO_Port, DW_CS_Pin, GPIO_PIN_SET);

	//decamutexoff(stat); //TODO: remove the comment, placed for debug purpose

	__asm volatile ("MOV %0, R7" : "=r" (lr2));
	lr2 = *(uint32_t*)(lr2+28);

	if (lr1 != lr2)
	{
		while(1);
	}

	return 0;
}

/****************************************************************************//**
 *
 *                              END OF DW1000 SPI section
 *
 *******************************************************************************/

