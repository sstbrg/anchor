/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "gpdma.h"
#include "icache.h"
#include "memorymap.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "dw1000.h"
#include "../Lora/Inc/Lora.hpp"
#include "uart_communication.h"
#include "Led.h"
#include "flash_handler.h"
#include "burn_mode.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t cable_id = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_NVIC_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void SetAnchor_cable_id(){
	// Anchor id range: 0 ~ 3
	 cable_id = ((HAL_GPIO_ReadPin(CABLE_ID_1_GPIO_Port, CABLE_ID_1_Pin)<<1) | HAL_GPIO_ReadPin(CABLE_ID_0_GPIO_Port, CABLE_ID_0_Pin));
	 dwmInfo.anchor_id = cable_id;
	 lora_rxInfo.anchor_id = cable_id;
}

int gDebug = false;

LoraRxInfo_t lora_rxInfo = { .status = 0, .no_lora = 1, .lora_msg_index = 0, .buffer_length = 0,
		.rssi = 0,		// average rssi
		.snr = 0,
		.tag_id =0,
		.new_data = LR_NO_VALID_DATA, .TxCounter = 0, .TagStatusUwb = 0,
		.RxCounter = 0,
		.anchor_id = 0,
		.mine_pc_id = PC_ID};

DwmInfo_t dwmInfo = { .anchor_id = 0, .no_uwb = 1,  .tag_dest = 0, .tof =
		0, .distance = 0, .dw_ready = DW_NO_VALID_DATA, .wrong_ID=false, .TagStatusLora = false,
		.RxToCounter = 0, .detec_pc_id = true, .mine_pc_id = PC_ID,
		.backoff_timer = 0, .TxCounter = 0, .RxCounter = 0,
		.uart_income = false, .tag_imposter = false };


extern RadioFlags_t radioFlags;

status_bits errors = {0};

void printStt(void) {
//	uint8_t buff[100] = { 0 };
//	uint8_t len = snprintf((char*) buff, sizeof(buff),
//			"A%d:%s:%s:Dw%d:Lr%d\n\r", dwmInfo.anchor_id, VERSION, HW_VER,
//			dwmInfo.status, lora_rxInfo.status);
//
//	HAL_UART_Transmit(&huart1, buff, len, 100);
}

void print(const char *s) {
	//HAL_UART_Transmit(&huart1, (uint8_t*) s, strlen(s), 100);
}

void printP(const char *s, const char *p) {
//	uint8_t buff[100] = { 0 };
//	uint8_t len = snprintf((char*) buff, sizeof(buff), s, p);
//
//	HAL_UART_Transmit(&huart1, buff, len, 100);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPDMA1_Init();
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_ICACHE_Init();
  MX_SPI3_Init();
  MX_TIM2_Init();
  MX_TIM4_Init();
  MX_SPI2_Init();
  MX_USART3_UART_Init();

  /* Initialize interrupts */
  MX_NVIC_Init();
  /* USER CODE BEGIN 2 */

	main_init(); //Init struct

	print("----------------------\r\n");
	printP(" Anchor Version: %s \r\n", VERSION);
	print("----------------------\r\n");

	HAL_TIM_Base_Start_IT(&htim4);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	 BMI088_Init(&bmi,&hspi1,IMU_SPI1_CS_GPIO_Port,IMU_SPI1_CS_Pin,IMU_NCS_GYR_GPIO_Port, IMU_NCS_GYR_Pin);

  	if (!dwmInit()) { // init failed
  		print("Init Failed\r\n");
  	} else {
  		print("Init DW1000 Succeed\r\n");
  		dwConfig(&config);
  	}
  	Lora_init(&lora_rxInfo, &dwmInfo);
  	if (lora_rxInfo.no_lora == 0) {
  		print("LORA Init Succeed\r\n");
  		Lora_Operation_RX();
  	} else {
  		print("LORA Init Failed\r\n");
  	}
  	errors.bits.no_LoRa  = lora_rxInfo.status;
  	errors.bits.no_UWB = dwmInfo.no_uwb;
	dwmStatus();

	S_UART_MESSAGE msg = { 0 };
	S_UART_MESSAGE reply = { 0 };

	while (1) {

		uint8_t RxLen = UART_GetMessage((uint8_t*) &msg, sizeof(msg));
		if ((RxLen != RX_EMPTY) && Validate_UART(&msg, RxLen)) {
			switch (msg.header.opcode) {
			case UART_OPCODE_BURN: {
				UART_Reply_Burn_msg(&msg,&reply);
				break;
			}

			case UART_OPCODE_SEARCH_TWR: {
  				dwmInfo.tag_imposter = false;
				if ((dwmInfo.backoff_timer < _1ms_tick) && (!dwmInfo.no_uwb)) {
					dwmInfo.backoff_timer = 0;
					dwmInfo.tag_dest = msg.op_twr_req.tag_id;
					dwRange();
				}
				if (!lora_rxInfo.no_lora && (lora_rxInfo.freq != RF_FREQ_TAG( msg.op_twr_req.tag_id))) {
					lora_rxInfo.tag_id = msg.op_twr_req.tag_id;
				}
				UART_Reply_Search_Twr(&msg, &reply);
				break;
			}

			case UART_OPCODE_SET_ID:
				{
					uint64_t Data = msg.set_id_req.new_id;
					uint8_t error;
					error = Flash_Erase(FLASH_SELF_ID_PAGE) != HAL_OK;
					if (error){
						UART_Reply_Set_Self_ID(&msg, &reply, error);
						break;
					}
					error = Flash_Write(FLASH_SELF_ID_ADDRESS, &Data, 1) != HAL_OK;
					UART_Reply_Set_Self_ID(&msg, &reply, error);
					break;
				}

  			case UART_OPCODE_STATUS: {
  				dwmStatus();
  				Lora_Status();
  				UART_Reply_Status(&msg, &reply);
  				break;
  			}

  			case UART_OPCODE_DIAGNOSTIC_STATUS: {
  				if(msg.op_sttd_req.UWB_enable_EVC == 1){
  					/*enable counter EVC ( error counters)
  			  		* Once its enabled it *CAN'T be* disabled.
  			  		*/
  			  		dwt_configeventcounters(true);
  				}else if(msg.op_sttd_req.UWB_enable_EVC == 0xff){
  			  		/*only way to reset EVC is to reset
  			  		 * it and to use dw again must reset STM
  			  		 */
  			  		UART_Reply_Status_UWB_Diag(&msg, &reply);
  			  		dwt_softreset();
  			  	  	HAL_NVIC_SystemReset();
  			  	}

  			  	dwmDiagStatus();
  			  	UART_Reply_Status_UWB_Diag(&msg, &reply);
  			  	break;
  			}
  			case UART_OPCODE_LOOPBACK: {
  				UART_SendMessage(&msg, msg.header.length);
  				break;
  			}

  			case UART_OPCODE_RESET: {
  				UART_Reply_Status(&msg, &reply);
  				HAL_Delay(1000);
  				HAL_NVIC_SystemReset();
  				break;
  			}
  			case UART_OPCODE_READ_UWB_RAW:{
  			  	dwmStatus();
  				UART_Reply_UWB_Raw(&msg, &reply);
  				break;
  			}
  			case UART_OPCODE_WRITE_UWB_RAW:{
  				dwt_write8bitoffsetreg(msg.op_write_uwb_raw_req.reg_id, msg.op_write_uwb_raw_req.reg_offset,msg.op_write_uwb_raw_req.buffer[0]);
  				UART_Reply_Write_UWB_Raw(&msg, &reply);
  				break;
  			}

  			case UART_OPCODE_BIT_CONTROL:{
  				dwmInfo.tag_imposter = msg.op_bit_req.tag_imposter;
  				UART_Reply_BIT_Control(&msg, &reply);
  				break;
  			}
  			default:
  				UART_Reply_error(&msg, &reply);
  				break;
  			}
  		}
  		else if(!dwmInfo.no_uwb){
  			if(dwmInfo.tag_imposter){
  				dwTagMode();
  			}else{
  				dwScanMode();
  			}
  		}

  		Led_Maintanence();
  		if (gDebug)
  		{
  			Lora_Debug();
  		}
		if (Lora_RXIdle()) {
			if(dwmInfo.tag_imposter) {
				static bool lora_started_tx = false;
				if(Lora_TXIdle()){
					TAG_Lora_Operation_TX(errors);
				}else if (!lora_started_tx){
					lora_started_tx = true;
				  	TAG_Lora_Operation_TX(errors);
				}
	  		}
			else {
				Lora_Operation_RX();
			}
		}
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMBOOST = RCC_PLLMBOOST_DIV1;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = 8;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 1;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLLVCIRANGE_1;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_PCLK3;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief NVIC Configuration.
  * @retval None
  */
static void MX_NVIC_Init(void)
{
  /* EXTI4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_IRQn);
  /* TIM4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(TIM4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(TIM4_IRQn);
  /* GPDMA1_Channel0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(GPDMA1_Channel0_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(GPDMA1_Channel0_IRQn);
}

/* USER CODE BEGIN 4 */
void main_init() {
	SetAnchor_cable_id();

	lora_rxInfo.new_data = LR_NO_VALID_DATA;
	lora_rxInfo.TxCounter = 0;
	lora_rxInfo.buffer_length = 0;
	lora_rxInfo.lora_msg_index = 0;
	lora_rxInfo.rssi = 0;
	lora_rxInfo.snr = 0;

	dwmInfo.tof = 0;
	dwmInfo.dw_ready = DW_NO_VALID_DATA;
	dwmInfo.tag_dest = 33;
	dwmInfo.distance = 0;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
