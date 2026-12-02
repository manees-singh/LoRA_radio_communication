#include "rfm9x.h"
#include "stm32f446xx.h"
#include "spi.h"
#include "gpio.h"
#include "stdint.h"


//three registers holding the value of the frequency of operation


uint8_t rfm9x_read_register(uint8_t address){

			cs_enable();

			spi_transfer(address & 0x7F); //wait while LoRa module decode what value to send, address phase
			// & 0x7F ensures that we bitmask for reading the register
			uint8_t value= spi_transfer(0x00); //data phase

			while(SPI1->SR & SPI_SR_BSY);
			cs_disable();
			return value;
}


void rfm9x_write_register(uint8_t address, uint8_t value){

			cs_enable();

			spi_transfer(address | 0x80); //wait while LoRa module decode what value to send, address phase
			// & 0x80 ensures that we bitmask for reading the register as bit[7] has to be 1 for write
			spi_transfer(value); //data phase

			while(SPI1->SR & SPI_SR_BSY);
			cs_disable();

}

void rfm9x_set_fr(uint32_t frequency){//sets the frequency of the module

			uint32_t frf= (((uint64_t)frequency<<19)/32000000UL);

			rfm9x_write_register(RFM9X_REGFRFMSB, (frf>>16) & 0xFF); // we are bitmasking with 0xFF
			rfm9x_write_register(RFM9X_REGFRFMID, (frf>>8) & 0xFF);
			rfm9x_write_register(RFM9X_REGFRFLSB, frf & 0xFF);
}

void rfm9x_modem_config(void){

	rfm9x_write_register(RFM9X_REG_MODEM_CONFIG1,0x74);
	rfm9x_write_register(RFM9X_REG_MODEM_CONFIG2,0x74);
	rfm9x_write_register(RFM9X_REG_MODEM_CONFIG3,0x04);
	rfm9x_write_register(RFM9X_REG_PREAMBLE_MSB,0x00 );
	rfm9x_write_register(RFM9X_REG_PREAMBLE_LSB,0x08);
	rfm9x_write_register(0x39,0x12); //sync word

}

void rfm9x_set_txpower(void){
	rfm9x_write_register(RFM9X_REG_PA_CONFIG,0x88); // using the boost with +10dBm
	rfm9x_write_register(RFM9X_REG_PA_DAC,0x84); //keeping hte default value

}

//lora by default starts in fsk mode, so need to change it into LoRa while sleep
uint8_t rfm9x_init(void){
	uint8_t opmode;
	opmode = rfm9x_read_register(RFM9X_REG_OPMODE);

	rfm9x_write_register(RFM9X_REG_OPMODE, opmode & ~0x07U); // resets all the modes and sedn it to sleep

	//LoRa mode while it's in sleep mode
	rfm9x_write_register(RFM9X_REG_OPMODE, 0x80);
	opmode=rfm9x_read_register(RFM9X_REG_OPMODE);

	if (!(opmode & 0x80)){
		return 0;
	}
	//entering standby mode
	rfm9x_write_register(RFM9X_REG_OPMODE, 0x81);
	return (rfm9x_read_register(RFM9X_REG_OPMODE)==0x81);
}

uint8_t rfm9x_send_packet(const uint8_t *data, uint8_t length){// here data is the pointer to address on sTM32
	if (data==0 || length ==0){
		return 0;
	}

	//initialize the pointer for the txaddress
	rfm9x_write_register(RFM9X_REG_TX_BASE_ADDR,0x00);

	//point our fifo pointer at the same register value
	rfm9x_write_register(RFM9X_REG_FIFO_ADDR_PTR, 0x00);

	for(uint8_t i=0; i<length; i++){
		rfm9x_write_register(RFM9X_REG_FIFO,data[i]);// each increment is by 1 byte
	}

	rfm9x_write_register(RFM9X_PAYLOAD_LENGTH,length);
	rfm9x_write_register(RFM9X_REG_IRQ_FLAGS, 0x08); //tx done mode

	//enter the transmit mode
	rfm9x_write_register(RFM9X_REG_OPMODE, 0x83);

	uint32_t timeout = 1000000UL;

	while (!(rfm9x_read_register(RFM9X_REG_IRQ_FLAGS)
	         & (1U << 3))){ // this is just to prevent stalling
		if (--timeout ==0){	//checks if the tx done mode is set or not if not then it waits otherwise goes to the standby mode
			rfm9x_write_register(RFM9X_REG_OPMODE, 0x81);
			return 0;
		}

	}

	rfm9x_write_register(RFM9X_REG_IRQ_FLAGS,0x08);
	return 1;
}

void rfm9x_start_rx(void){
	rfm9x_write_register(RFM9X_REG_OPMODE, 0x81);
	rfm9x_write_register(RFM9X_REG_RX_BASE_ADDR, 0x00); //Received buffer starts here
	rfm9x_write_register(RFM9X_REG_IRQ_FLAGS, 0xFF); //clears all the irq flags
	rfm9x_write_register(RFM9X_REG_OPMODE,0x85); //RX continuous mode
}

uint8_t rfm9x_receive_packet(uint8_t *buffer, uint8_t capacity){
	uint8_t flag = rfm9x_read_register(RFM9X_REG_IRQ_FLAGS);

	//chek for the Rxdone
	if(!(flag & (1U<<6))){ //Rxdone =0 no packet recieved yet
		return 0;			//if that's the case return back to the main function
	}

	//check for hte CRC error
	if((flag & (1U<<5))){ //returns to the main function if there is CRC_ERROR
			rfm9x_write_register(RFM9X_REG_IRQ_FLAGS,0x60);//clear Rxdone and CRC error before returning to main
			return 0;
			}

	//Read recieved payload length
	uint8_t length= rfm9x_read_register(RFM9X_REG_RX_NB_BYTES);

	//check if it's under the capacity, otherwise buffer overflow
	if(length > capacity){
		rfm9x_write_register(RFM9X_REG_IRQ_FLAGS,0x40); //clear the Rxdone status
		return 0; //writing 1 to the 1U<<6 clears the Rxdone flag
	}

	uint8_t current = rfm9x_read_register(RFM9X_REG_RX_CURR_ADDR);//access the RX pointer
	rfm9x_write_register(RFM9X_REG_FIFO_ADDR_PTR,current);// pointing the fifo pointer at the rx pointer

	for(uint8_t i=0; i<length; i++){
		buffer[i]= rfm9x_read_register(RFM9X_REG_FIFO); //fifo itself increments the pointer after each read
				//so just reading the register value automatically increments the pointer on each iteration
	}
	rfm9x_write_register(RFM9X_REG_IRQ_FLAGS,0x40); //clear the RxDone
	return length;


}

