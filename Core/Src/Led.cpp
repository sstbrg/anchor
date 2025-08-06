#include "Led.h"

uint32_t StatusTimeout = 0;
uint32_t LinkTimeout = 0;
uint32_t batteryTimeout = 0;

void Status_Led_Color(enum LedColor color, uint32_t Timeout) {
	switch (color) {
	case RED: //BIT Failed
		HAL_GPIO_WritePin(PNL_BIT_FAILED_GPIO_Port, PNL_BIT_FAILED_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PNL_BIT_PASSED_GPIO_Port, PNL_BIT_PASSED_Pin, GPIO_PIN_RESET);
		break;
	case GREEN: //BIT Failed
		HAL_GPIO_WritePin(PNL_BIT_PASSED_GPIO_Port, PNL_BIT_PASSED_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PNL_BIT_FAILED_GPIO_Port, PNL_BIT_FAILED_Pin, GPIO_PIN_RESET);
		break;
	case OFF:
	default:
		HAL_GPIO_WritePin(PNL_BIT_PASSED_GPIO_Port, PNL_BIT_PASSED_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(PNL_BIT_FAILED_GPIO_Port, PNL_BIT_FAILED_Pin, GPIO_PIN_RESET);
		break;
	}
	StatusTimeout = _1ms_tick + Timeout;
}

void Link_Led(enum LedColor color, uint32_t Timeout) {
	switch (color) {
	case GREEN:
		HAL_GPIO_WritePin(PNL_LINKUP_GPIO_Port, PNL_LINKUP_Pin, GPIO_PIN_SET);
		break;
	case OFF:
		HAL_GPIO_WritePin(PNL_LINKUP_GPIO_Port, PNL_LINKUP_Pin, GPIO_PIN_RESET);
		break;
	default:
		HAL_GPIO_WritePin(PNL_LINKUP_GPIO_Port, PNL_LINKUP_Pin, GPIO_PIN_RESET);
		break;
	}
	LinkTimeout = _1ms_tick + Timeout;
}

void Battery_Led(uint8_t soc, uint32_t Timeout) {
	HAL_GPIO_WritePin(PNL_BAT_STAT0_GPIO_Port, PNL_BAT_STAT0_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(PNL_BAT_STAT1_GPIO_Port, PNL_BAT_STAT1_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(PNL_BAT_STAT2_GPIO_Port, PNL_BAT_STAT2_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(PNL_BAT_STAT3_GPIO_Port, PNL_BAT_STAT3_Pin, GPIO_PIN_RESET);
	int ledNum = SOC_TO_LED(soc);
	switch (ledNum) {
	case 4:
		HAL_GPIO_WritePin(PNL_BAT_STAT0_GPIO_Port, PNL_BAT_STAT0_Pin, GPIO_PIN_SET);
		/* no break */
	case 3:
		HAL_GPIO_WritePin(PNL_BAT_STAT1_GPIO_Port, PNL_BAT_STAT1_Pin, GPIO_PIN_SET);
		/* no break */
	case 2:
		HAL_GPIO_WritePin(PNL_BAT_STAT2_GPIO_Port, PNL_BAT_STAT2_Pin, GPIO_PIN_SET);
		/* no break */
	case 1:
		HAL_GPIO_WritePin(PNL_BAT_STAT3_GPIO_Port, PNL_BAT_STAT3_Pin, GPIO_PIN_SET);
		break;
	default:
		HAL_GPIO_WritePin(PNL_BAT_STAT0_GPIO_Port, PNL_BAT_STAT0_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(PNL_BAT_STAT1_GPIO_Port, PNL_BAT_STAT1_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(PNL_BAT_STAT2_GPIO_Port, PNL_BAT_STAT2_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(PNL_BAT_STAT3_GPIO_Port, PNL_BAT_STAT3_Pin, GPIO_PIN_RESET);
		break;
	}
	batteryTimeout = _1ms_tick + Timeout;
}

void Led_Maintanence(void) {

	if (_1ms_tick - StatusTimeout > STATUS_LED_TIMEOUT) {
		Status_Led_Color(OFF, 0);
		StatusTimeout = INVALID_TIMEOUT;
	}

	if (_1ms_tick - LinkTimeout > LINK_LED_TIMEOUT) {
		Link_Led(OFF, 0);
		LinkTimeout = INVALID_TIMEOUT;
	}

	if (_1ms_tick - batteryTimeout > BATTERY_LED_TIMEOUT) {
		uint16_t soc =  0;//AbsoluteStateOfCharge(&hi2c2);
		Battery_Led(soc, 0);
		batteryTimeout = INVALID_TIMEOUT;
	}
}

