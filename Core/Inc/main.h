/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32u5xx_hal.h"
#include "stm32u5xx_nucleo.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include "deca_device_api.h"
#include "deca_regs.h"
#include "flash_handler.h"
#include "BMI088.h"
//#include "uart_communication.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
/*
 * 1.5.3	-	added Get Status command from pc: 0xFE on COM
 * C1.6.01	-	1.	changed spi2 clock config.
 * 				2.	added dwmInfo.uart_income == true to uart3 irq catch to stop dwScanMode()
 * C1.6.02 	-	added missing opcode parts after merge
 * C1.6.03	-	1.	changed self_id parsing. 16:2 - PC_ID, 1:0 - anchor_id.
 * 				2.	anchor id is read from gpio upon power up.
 * 				3.	changed pc_id value doesnt requires stm reset anymore.
 * C1.6.05	-	changed BackOff, TagImposter pc_id and anchor_id split and parsing to twr arrays
 * C1.6.06	-	1.changed anchor struct for twr messages
 * 				2.changed SELECTOR_STAT gpio direction to input.
 * C1.6.07	-	fixed DMA disappearing from ioc.
 * C1.6.08	-	fixed id parsing in lora
 */
#define VERSION "sC1.6.08"
#define HW_VER "h0"

#define IS_TAG false

#define PC_ID SELF_ID
#define LORA_RX_BUFFER_SIZE 5

//#define ANCHOR_NUM 3  //replaced by SELF_ID

typedef union {
	uint8_t all;
	struct
	{
		uint8_t checksum 	:1;		//	0 (  1): checksum error
		uint8_t flash_error :1;		//	1 (  2): flash error
		uint8_t no_LoRa 	:1;		//	2 (  4): no Lora
		uint8_t no_UWB 		:1;		//	3 (  8): no UWB
		uint8_t UWB_Backoff :1;		//	4 ( 16): UWB backoff
		uint8_t no_tag_key  :1;		//	5 ( 32): no tag key
		uint8_t wrong_UWB_ID:1;		//	6 ( 64): wrong uwb return index
		uint8_t no_IMU 		:1;		//	7 (128): no IMU
		} bits;
}status_bits;


typedef struct {
	uint8_t status;
	uint8_t no_lora;
    uint8_t raw_buffer[LORA_RX_BUFFER_SIZE];
    uint8_t lora_msg_index;
    uint8_t buffer_length;
    int8_t rssi;		// average rssi
    int8_t snr;
    uint16_t tag_id;
    uint8_t tag_soc;
    status_bits tag_errors;
    uint8_t new_data;
    int8_t TxCounter;
    uint8_t TagStatusUwb;
    uint32_t RxCounter;
    uint32_t freq;
    uint8_t anchor_id;
    uint16_t mine_pc_id;
}LoraRxInfo_t;

#pragma pack (push, 1)
typedef struct {
	uint8_t msg_index ;
	uint16 tag_id;
	uint8_t soc;
	uint8_t tag_errors;
}sLoRaMsg;
#pragma pack (pop)

typedef struct {
	uint8_t anchor_id;
	dwt_rxdiag_t diagnostics;
	dwt_deviceentcnts_t counter;
	uint8_t no_uwb;
	uint16_t tag_dest;
	double tof;
	uint32_t distance;
	uint8_t dw_ready;
	bool wrong_ID;
	uint8_t TagStatusLora;
	uint32_t statusReg;
	uint32_t auxData;
	uint32_t RxToCounter;
	bool detec_pc_id;
	uint16_t mine_pc_id;
	uint32_t backoff_timer;
	uint32_t TxCounter;
	uint32_t RxCounter;
	bool uart_income;
	bool tag_imposter;
} DwmInfo_t;


typedef struct{
	uint8_t rf_info[RX_FINFO_LEN];
	uint8_t rf_fqual[RX_FQUAL_LEN];
	uint8_t rf_ttcki_id[RX_TTCKI_LEN];
	uint8_t rf_ttcko_id[RX_TTCKO_LEN];
} DwmExtra_data;

extern uint32_t _1ms_tick;

void main_init();
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define VER_R1_Pin GPIO_PIN_2
#define VER_R1_GPIO_Port GPIOE
#define VER_R2_Pin GPIO_PIN_3
#define VER_R2_GPIO_Port GPIOE
#define SX_DIO1_Pin GPIO_PIN_4
#define SX_DIO1_GPIO_Port GPIOE
#define SX_DIO1_EXTI_IRQn EXTI4_IRQn
#define LED_R_Pin GPIO_PIN_5
#define LED_R_GPIO_Port GPIOE
#define LED_G_Pin GPIO_PIN_6
#define LED_G_GPIO_Port GPIOE
#define SX_BUSY_Pin GPIO_PIN_13
#define SX_BUSY_GPIO_Port GPIOC
#define LED_B_Pin GPIO_PIN_8
#define LED_B_GPIO_Port GPIOF
#define PNL_LINKUP_Pin GPIO_PIN_0
#define PNL_LINKUP_GPIO_Port GPIOA
#define IMU_INT_ACC_Pin GPIO_PIN_1
#define IMU_INT_ACC_GPIO_Port GPIOA
#define IMU_INT_GYR_Pin GPIO_PIN_2
#define IMU_INT_GYR_GPIO_Port GPIOA
#define IMU_SPI1_CS_Pin GPIO_PIN_4
#define IMU_SPI1_CS_GPIO_Port GPIOA
#define IMU_SPI1_SCK_Pin GPIO_PIN_5
#define IMU_SPI1_SCK_GPIO_Port GPIOA
#define IMU_SPI1_MISO_Pin GPIO_PIN_6
#define IMU_SPI1_MISO_GPIO_Port GPIOA
#define IMU_SPI1_MOSI_Pin GPIO_PIN_7
#define IMU_SPI1_MOSI_GPIO_Port GPIOA
#define IMU_NCS_GYR_Pin GPIO_PIN_0
#define IMU_NCS_GYR_GPIO_Port GPIOB
#define PNL_BIT_FAILED_Pin GPIO_PIN_1
#define PNL_BIT_FAILED_GPIO_Port GPIOB
#define PNL_BIT_PASSED_Pin GPIO_PIN_12
#define PNL_BIT_PASSED_GPIO_Port GPIOF
#define PNL_BAT_STAT3_Pin GPIO_PIN_15
#define PNL_BAT_STAT3_GPIO_Port GPIOF
#define PNL_BAT_STAT2_Pin GPIO_PIN_8
#define PNL_BAT_STAT2_GPIO_Port GPIOE
#define PNL_BAT_STAT1_Pin GPIO_PIN_11
#define PNL_BAT_STAT1_GPIO_Port GPIOE
#define PNL_BAT_STAT0_Pin GPIO_PIN_14
#define PNL_BAT_STAT0_GPIO_Port GPIOE
#define SELECTOR_STAT_Pin GPIO_PIN_10
#define SELECTOR_STAT_GPIO_Port GPIOB
#define CABLE_ID_1_Pin GPIO_PIN_13
#define CABLE_ID_1_GPIO_Port GPIOB
#define CABLE_ID_0_Pin GPIO_PIN_14
#define CABLE_ID_0_GPIO_Port GPIOB
#define FTDI_USART3_TX_Pin GPIO_PIN_8
#define FTDI_USART3_TX_GPIO_Port GPIOD
#define FTDI_USART3_RX_Pin GPIO_PIN_9
#define FTDI_USART3_RX_GPIO_Port GPIOD
#define FTDI_NPWREN_Pin GPIO_PIN_10
#define FTDI_NPWREN_GPIO_Port GPIOD
#define SX_LED_RX_Pin GPIO_PIN_9
#define SX_LED_RX_GPIO_Port GPIOC
#define SX_LED_TX_Pin GPIO_PIN_8
#define SX_LED_TX_GPIO_Port GPIOA
#define SX_OPT_Pin GPIO_PIN_9
#define SX_OPT_GPIO_Port GPIOA
#define SX_Mode_SX126x_Pin GPIO_PIN_10
#define SX_Mode_SX126x_GPIO_Port GPIOA
#define SX_Mode_FRx_Pin GPIO_PIN_11
#define SX_Mode_FRx_GPIO_Port GPIOA
#define SX_RESET_Pin GPIO_PIN_12
#define SX_RESET_GPIO_Port GPIOA
#define DW_PA_BYPASS_Pin GPIO_PIN_15
#define DW_PA_BYPASS_GPIO_Port GPIOA
#define DW_SPI3_SCK_Pin GPIO_PIN_10
#define DW_SPI3_SCK_GPIO_Port GPIOC
#define DW_SPI3_MISO_Pin GPIO_PIN_11
#define DW_SPI3_MISO_GPIO_Port GPIOC
#define DW_SPI3_MOSI_Pin GPIO_PIN_12
#define DW_SPI3_MOSI_GPIO_Port GPIOC
#define DW_RESET_Pin GPIO_PIN_0
#define DW_RESET_GPIO_Port GPIOD
#define SX_SPI2_SCK_Pin GPIO_PIN_1
#define SX_SPI2_SCK_GPIO_Port GPIOD
#define DW_CS_Pin GPIO_PIN_2
#define DW_CS_GPIO_Port GPIOD
#define SX_SPI2_MISO_Pin GPIO_PIN_3
#define SX_SPI2_MISO_GPIO_Port GPIOD
#define SX_SPI2_MOSI_Pin GPIO_PIN_4
#define SX_SPI2_MOSI_GPIO_Port GPIOD
#define DW_WAKEUP_Pin GPIO_PIN_10
#define DW_WAKEUP_GPIO_Port GPIOG
#define SX_ANT_SW_Pin GPIO_PIN_6
#define SX_ANT_SW_GPIO_Port GPIOB
#define SX_SPI2_CS_Pin GPIO_PIN_7
#define SX_SPI2_CS_GPIO_Port GPIOB
#define DW_IRQ_Pin GPIO_PIN_8
#define DW_IRQ_GPIO_Port GPIOB
#define VER_R0_Pin GPIO_PIN_1
#define VER_R0_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */
void print(const char *s);
void printP(const char *s, const char *p);
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
