#include <string.h>
#include "flash_handler.h"
#include "main.h"

void Update_Cash_Mem(void);

HAL_StatusTypeDef Flash_Write(uint32_t address, uint64_t *data,
		uint32_t num_of_quadwords) {
	HAL_StatusTypeDef status;
	uint32_t i;
	// Unlock Flash
	HAL_FLASH_Unlock();

	// Write data in 128-bit (16-byte) chunks
	for (i = 0; i < num_of_quadwords; i++) {
		status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_QUADWORD, address,
				(uint32_t) data);
		address += 16;
		data += 2;
		if (status != HAL_OK) {
			break;
		}
	}
	// Lock Flash
	HAL_FLASH_Lock();
	Update_Cash_Mem();
	return status;
}

HAL_StatusTypeDef Flash_Erase(uint32_t page) {
	HAL_StatusTypeDef status;
	__IO uint32_t *reg_cr;
	// Unlock Flash
	HAL_FLASH_Unlock();

	/* Wait for last operation to be completed */
	status = FLASH_WaitForLastOperation(FLASH_TIMEOUT_VALUE);

	if (status == HAL_OK) {
		/* Access to SECCR or NSCR depends on operation type */
		reg_cr = IS_FLASH_SECURE_OPERATION() ? &(FLASH->SECCR) : &(FLASH->NSCR);
		FLASH_PageErase(page, FLASH_USER_BANK);
		/* Wait for last operation to be completed */
		status = FLASH_WaitForLastOperation(FLASH_TIMEOUT_VALUE);

		/* If the erase operation is completed, disable the associated bits */
		CLEAR_BIT((*reg_cr),
				(FLASH_NSCR_PER) & (~(FLASH_NON_SECURE_MASK)));
	}
	// Lock Flash
	HAL_FLASH_Lock();

	return status;
}

void Update_Cash_Mem(){
	ICACHE->CR &= ~ICACHE_CR_EN;
	ICACHE->CR |= ICACHE_CR_CACHEINV;
	ICACHE->CR |= ICACHE_CR_EN;
}





