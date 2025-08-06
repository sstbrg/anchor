#include <Lora.hpp>
#include <stm32u5xx_hal_def.h>
#include "main.h"

/*!
 * Radio events function pointer
 */
static RadioCallbacks_t RadioEvents = {
    .txDone = &OnTxDone,
    .rxDone = &OnRxDone,
    .rxPreambleDetect = NULL,
    .rxSyncWordDone = NULL,
    .rxHeaderDone = NULL,
    .txTimeout = &OnTxTimeout,
    .rxTimeout = &OnRxTimeout,
    .rxError = &OnRxError,
    .cadDone = NULL,
};

volatile AppStates_t TxState = SEND_PACKET;
volatile AppStates_t RxState = RECEIVE_PACKET;

RadioConfigurations_t radioConfiguration;
RadioFlags_t radioFlags = {
	    .rxDone = false,
	    .rxError = false,
	    .rxTimeout = false,
	    .txDone = false,
	    .txTimeout = false,
		.RxOrTx = Rx,
};

//const Messages_t *messageToSend = &PingMsg;
extern LoraRxInfo_t lora_rxInfo;
extern uint8_t cable_id;
extern uint8_t cable_id;
DwmInfo_t * dwmInfoPtr;

SX126xHal Radio(&hspi2, SX_SPI2_CS_GPIO_Port, SX_SPI2_CS_Pin,
				SX_BUSY_GPIO_Port, SX_BUSY_Pin, SX_DIO1_GPIO_Port, SX_DIO1_Pin,
				NULL, 0, NULL, 0, // Represent DIO2 and DIO3
				SX_RESET_GPIO_Port, SX_RESET_Pin, SX_Mode_FRx_Pin, SX_Mode_SX126x_Pin,
				SX_ANT_SW_GPIO_Port, SX_ANT_SW_Pin, &RadioEvents);




void Lora_init(LoraRxInfo_t* pLoraRxInfo, DwmInfo_t * inDwmInfoPtr)
{
//	RxState = RECEIVE_PACKET;
	dwmInfoPtr = inDwmInfoPtr;
	Radio.Init();
	SetConfiguration(&radioConfiguration , inDwmInfoPtr->tag_dest);
	ConfigureGeneralRadio(&Radio, &radioConfiguration);
//	Radio.SetRx(radioConfiguration.rxTimeout);
//	lora_rxInfo = pLoraRxInfo;

	Lora_Status();
	if(lora_rxInfo.no_lora){
		return;
	}

	lora_rxInfo.buffer_length = LORA_RX_BUFFER_SIZE;
	lora_rxInfo.rssi = 0;
	lora_rxInfo.snr = 0;
	lora_rxInfo.TxCounter = 0;
	lora_rxInfo.new_data = LR_NO_VALID_DATA;
	lora_rxInfo.freq = radioConfiguration.rfFrequency;
//	Lora_Operation_RX();
	}

void Lora_Status(){
//	lora_rxInfo.exist = (uint8_t)Radio.GetDeviceErrors().Value; // deep error analysis
	__disable_irq();
	lora_rxInfo.no_lora = !Radio.ReadReg(RADIO_GET_STATUS);//alive or not , exist: 0 = alive, 1 = dead
	__enable_irq();
}

RadioStatus_t status;

void Lora_Operation_RX(){
	HAL_GPIO_WritePin(SX_LED_TX_GPIO_Port, SX_LED_TX_Pin, GPIO_PIN_RESET);
	sLoRaMsg* p_lora_msg;
	lora_rxInfo.rssi = 0;
	lora_rxInfo.snr = 0;
	HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
	if(radioFlags.rxDone == true){
		radioFlags.rxDone = false;
		Radio.GetPayload(lora_rxInfo.raw_buffer, &lora_rxInfo.buffer_length, LORA_RX_BUFFER_SIZE);

	//		printf("%d , %d \n", lora_rxInfo.rssi,lora_rxInfo.snr);
		p_lora_msg = (sLoRaMsg*)lora_rxInfo.raw_buffer;
		if(p_lora_msg->tag_id == lora_rxInfo.tag_id){ //check for Lora Tag ID
			lora_rxInfo.lora_msg_index = p_lora_msg->msg_index;
			lora_rxInfo.tag_soc = p_lora_msg->soc;
			lora_rxInfo.tag_errors.all = p_lora_msg->tag_errors;

			lora_rxInfo.new_data = VALID_DATA;
				//lora_rxInfo.rssi = Radio.GetRssiInst();
			lora_rxInfo.RxCounter++;
			GetRssiSnr(&lora_rxInfo.rssi, &lora_rxInfo.snr);
		//			printf("buffer = %d\n\r", lora_rxInfo.buffer[0]);
		//	    	printf("%d , %d \n", lora_rxInfo.rssi,lora_rxInfo.snr);
			HAL_GPIO_TogglePin(SX_LED_RX_GPIO_Port, SX_LED_RX_Pin);
		}
	}


	if(radioFlags.rxTimeout == true){
		radioFlags.rxTimeout = false;
	}

	ConfigureRadioRx(&Radio, &radioConfiguration);
	Radio.ClearIrqStatus(0xFFFF);
	Radio.SetRx(radioConfiguration.rxTimeout);
	status = Radio.GetStatus();
}

void Lora_Operation_TX( void )
{
	radioFlags.txDone = false;
	uint16_t srambeld_id = scramble(dwmInfoPtr->tag_dest);
	Messages_t MessageToSend = {(uint8_t)(((lora_rxInfo.mine_pc_id << 2) & 0xfc) | lora_rxInfo.anchor_id),
								(uint8_t)((lora_rxInfo.mine_pc_id >> (8+2)) & 0xff),
								(uint8_t)(srambeld_id >> 8),
								(uint8_t)(srambeld_id & 0xFF)};
	PrepareBuffer(&Radio, &MessageToSend);
	ConfigureRadioTx(&Radio, &radioConfiguration);
	Radio.SetTx(radioConfiguration.txTimeout);
	HAL_GPIO_TogglePin(SX_LED_TX_GPIO_Port, SX_LED_TX_Pin); // Turn LED On
}

uint16_t scramble(uint16_t self_id) {
    self_id ^= (self_id >> 8);         // Step 1: XOR high and low bytes
    self_id *= 0xD4BB;                 // Step 2: Multiply by 0xD4BB
    self_id ^= 0x1234;                 // Step 3: XOR with fixed mask
    self_id *= 0x1B51;                 // Step 4: Multiply by 0x1B51
    self_id ^= 0x5678;                 // Step 5: XOR with fixed mask
    return self_id;
}

void TAG_Lora_Operation_TX(status_bits errors) {
	static uint8_t lora_msg_index = 0;
	radioFlags.txDone = false;
//	radioFlags.rxTimeout = false;

	if (++lora_msg_index == MAX_INDEX)
		lora_msg_index = 0; //0 = Daniel, //1 = Chen

//	lora_rxInfo.pay_load = lora_msg_index; // TODO: delete,for debug use
	uint8_t soc_battery = 0;
	TAG_Messages_t PingMsg = {lora_msg_index,
			(uint8_t)(((lora_rxInfo.mine_pc_id << 2) & 0xfc) | lora_rxInfo.anchor_id),
			(uint8_t)((lora_rxInfo.mine_pc_id >> (8+2)) & 0xff),
			soc_battery,
			errors.all };
	TAG_Messages_t *messageToSend = &PingMsg;
	TAG_PrepareBuffer(&Radio, messageToSend);
	ConfigureRadioTx(&Radio, &radioConfiguration);
	Radio.SetTx(radioConfiguration.txTimeout);

	HAL_GPIO_TogglePin(SX_LED_TX_GPIO_Port, SX_LED_TX_Pin); // Turn LED On
}

void ConfigureRadioTx(SX126xHal *radio, RadioConfigurations_t *config){
    radio->SetDioIrqParams(config->irqTx, config->irqTx, IRQ_RADIO_NONE, IRQ_RADIO_NONE);
	radioFlags.RxOrTx = Tx;
}

void ConfigureRadioRx(SX126xHal *radio, RadioConfigurations_t *config){
    radio->SetDioIrqParams(config->irqRx, config->irqRx, IRQ_RADIO_NONE, IRQ_RADIO_NONE);
	radioFlags.RxOrTx = Rx;
}

void PrepareBuffer(SX126xHal *radio, const Messages_t *messageToSend){
    radio->SetPayload((uint8_t*)messageToSend, MESSAGE_SIZE);
}

void TAG_PrepareBuffer(SX126xHal *radio, const TAG_Messages_t *messageToSend){
    radio->SetPayload((uint8_t*)messageToSend, TAG_MESSAGE_SIZE);
}

void OnRxDone( void )
{
    radioFlags.rxDone= true;
//	Lora_Operation_RX();


}

void OnRxTimeout( void )
{
    radioFlags.rxTimeout = true;
//    Lora_Operation_RX();
}

void OnRxError( IrqErrorCode_t errCode )
{

    radioFlags.rxError = true;
    lora_rxInfo.status = 1; // error in Tx
//    Lora_Operation_RX();
}

void OnTxDone( void )
{
    radioFlags.txDone = true;
    HAL_GPIO_WritePin(SX_LED_RX_GPIO_Port, SX_LED_RX_Pin, GPIO_PIN_RESET); // Turn LED On
//    Lora_Operation_TX(dwmInfoPtr->tag_dest);
}

void OnTxTimeout( void )
{
    radioFlags.txTimeout = true;
    lora_rxInfo.status = 1; // error in Tx
    HAL_GPIO_WritePin(SX_LED_RX_GPIO_Port, SX_LED_RX_Pin, GPIO_PIN_RESET); // Turn LED On
//    Lora_Operation_TX(dwmInfoPtr->tag_dest);
}

void SetConfiguration(RadioConfigurations_t *config ,uint16_t tag_dest){
    config->irqRx = IRQ_RX_DONE | IRQ_RX_TX_TIMEOUT;
    config->irqTx = IRQ_TX_DONE | IRQ_RX_TX_TIMEOUT;
    config->rfFrequency =  RF_FREQ_TAG(tag_dest); // 904750000
    config->rxTimeout = RX_TIMEOUT_US;
    config->txPower = TX_OUTPUT_POWER;
    config->txRampTime = RADIO_RAMP_10_US;
    config->packetType = PACKET_TYPE_LORA;
    config->modParams.PacketType = PACKET_TYPE_LORA;
    config->modParams.Params.LoRa.Bandwidth = LORA_BANDWIDTH;
    config->modParams.Params.LoRa.CodingRate = LORA_CODINGRATE;
    config->modParams.Params.LoRa.LowDatarateOptimize = LORA_LOWDATARATEOPTIMIZE;
    config->modParams.Params.LoRa.SpreadingFactor = LORA_SPREADING_FACTOR;
    config->packetParams.PacketType = PACKET_TYPE_LORA;
    config->packetParams.Params.LoRa.CrcMode = LORA_CRC_MODE;
    config->packetParams.Params.LoRa.HeaderType = LORA_HEADER_TYPE;
    config->packetParams.Params.LoRa.InvertIQ = LORA_IQ;
    config->packetParams.Params.LoRa.PayloadLength = BUFFER_SIZE;
    config->packetParams.Params.LoRa.PreambleLength = LORA_PREAMBLE_LENGTH;
}

void ChangeConfigurations(RadioConfigurations_t *config, RadioLoRaBandwidths_t bw, RadioLoRaCodingRates_t cr, RadioLoRaSpreadingFactors_t sf){
	config->modParams.Params.LoRa.Bandwidth = bw;
	config->modParams.Params.LoRa.CodingRate = cr;
    config->modParams.Params.LoRa.SpreadingFactor = sf;
}
void ConfigureGeneralRadio(SX126xHal *radio, RadioConfigurations_t *config){
    radio->SetPacketType(config->packetType);
    radio->SetPacketParams(&config->packetParams);
    radio->SetModulationParams(&config->modParams);
    radio->SetRfFrequency(config->rfFrequency);
    radio->SetTxParams(config->txPower, config->txRampTime);
    radio->SetInterruptMode();
}

/**
 *
  * @brief  EXTI line falling detection callback.
  * @param  GPIO_Pin: Specifies the port pin connected to corresponding EXTI line.
  * @retval None
  */
void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
  /* Prevent unused argument(s) compilation warning */
  UNUSED(GPIO_Pin);

  /* NOTE: This function should not be modified, when the callback is needed,
           the HAL_GPIO_EXTI_Falling_Callback could be implemented in the user file
   */
  if(GPIO_Pin == SX_DIO1_Pin){
	  Radio.InvokeHandler();
	 /* ConfigureRadioRx(&Radio, &radioConfiguration);
	  Radio.SetRx(radioConfiguration.rxTimeout);*/
  }
}

void GetRssiSnr(int8_t *rssi, int8_t *snr)
{
    PacketStatus_t pkt_stat;
    Radio.GetPacketStatus(&pkt_stat);
    *rssi = pkt_stat.Params.LoRa.RssiPkt;
    *snr = pkt_stat.Params.LoRa.SnrPkt;

}

int Lora_TXIdle(void) {
	return (radioFlags.txDone || radioFlags.txTimeout);
}

int Lora_RXIdle(void) {
	return (radioFlags.rxDone || radioFlags.rxTimeout || radioFlags.rxError);
}

void Update_Lora_Config(LoraRxInfo_t* pLoraRxInfo, DwmInfo_t * inDwmInfoPtr){
	SetConfiguration(&radioConfiguration , inDwmInfoPtr->tag_dest);
	ConfigureGeneralRadio(&Radio, &radioConfiguration);
	pLoraRxInfo -> freq = radioConfiguration.rfFrequency;
}

//---------------------
uint16_t IrqStatus = 0;


void  Lora_Debug()
{
	IrqStatus = Radio.GetIrqStatus();
	status = Radio.GetStatus();
	Radio.ClearIrqStatus(0xFFFF);
}
