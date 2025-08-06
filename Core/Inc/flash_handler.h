/*
 * flash_hander.h
 *
 *  Created on: Mar 31, 2025
 *      Author: LironAvrmov
 */

#ifndef FLASH_HANDLER_H
#define FLASH_HANDLER_H

#include "stm32u5xx_hal.h"
#include <stdint.h>

#define FLASH_USER_ADDRESS  0x08200000    // Last flash address in bank 1
#define FLASH_USER_BANK FLASH_BANK_2

#define FLASH_SELF_ID_PAGE 0
#define FLASH_SELF_ID_ADDRESS  	0x08200000    // (bank 1, Page 0)

#define FLASH_KEY_PAGE 1
#define FLASH_KEY_ADDRESS  		0x08202000    // (bank 1, Page 1)

#define SELF_ID (*(uint16_t*)FLASH_SELF_ID_ADDRESS) // {PC_ID, ANCHOR_ID}
#define ID_MSB ((uint8_t)(SELF_ID >> 8))
#define ID_LSB ((uint8_t)(SELF_ID & 0xFF))

#ifdef __cplusplus
extern "C" {
#endif
HAL_StatusTypeDef Flash_Write(uint32_t address, uint64_t *data, uint32_t num_of_quadwords);
HAL_StatusTypeDef Flash_Erase(uint32_t page);

#ifdef __cplusplus
}
#endif


#endif
