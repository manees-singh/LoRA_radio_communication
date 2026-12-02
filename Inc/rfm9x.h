#ifndef RFM9X_H
#define RFM9X_H

#include <stdint.h>
#define RFM9X_REG_VERSION 0x42;

#define RFM9X_REGFRFMSB 0x06
#define RFM9X_REGFRFMID 0x07
#define RFM9X_REGFRFLSB 0x08

//initialzing the modem
#define RFM9X_REG_MODEM_CONFIG1 0x1D //configures the bandwidth, coding rate, headermode
#define RFM9X_REG_MODEM_CONFIG2 0x1E //spreading factor, and other on page 113
#define RFM9X_REG_MODEM_CONFIG3 0x26 //lowdata rate optimize, agcauto on

//declaring the preamble
#define RFM9X_REG_PREAMBLE_MSB 0x20
#define RFM9X_REG_PREAMBLE_LSB 0x21


//set up the transmitting power
#define RFM9X_REG_PA_CONFIG 0x09 // connects the signal to pin connecting antenna (high power)
#define RFM9X_REG_PA_DAC 0x4D //to enable max powerboost

//FIFO of the LoRA module
#define RFM9X_REG_FIFO 0x00
#define RFM9X_REG_OPMODE 0x01
#define RFM9X_REG_FIFO_ADDR_PTR 0x0D
#define RFM9X_REG_TX_BASE_ADDR 0x0E
#define RFM9X_REG_RX_BASE_ADDR 0x0F
#define RFM9X_REG_RX_CURR_ADDR 0x10
#define RFM9X_PAYLOAD_LENGTH 0x22
#define RFM9X_REG_FIFO_RX_BYTE_AD_PTR 0x25
#define RFM9X_REG_IRQ_FLAGS 0x12
#define RFM9X_REG_RX_NB_BYTES 0x13

//different modes on lora, changing the values of reg_opmode
#define RFM9X_MODE_SLEEP        0x00
#define RFM9X_MODE_STDBY        0x01
#define RFM9X_MODE_TX           0x03
#define RFM9X_MODE_RX_CONT      0x05
#define RFM9X_MODE_RX_SINGLE    0x06



//-------Functions----------//

uint8_t rfm9x_read_register(uint8_t address);
void rfm9x_write_register(uint8_t address, uint8_t value);
void rfm9x_set_fr(uint32_t frequency);

void rfm9x_modem_config(void);
void rfm9x_set_txpower(void);
uint8_t rfm9x_init(void);
uint8_t rfm9x_send_packet(const uint8_t *data, uint8_t length);
void rfm9x_start_rx(void);
uint8_t rfm9x_receive_packet(uint8_t *buffer, uint8_t capacity);




#endif
