#include <SPI.h>
#include <LoRa.h>

void setup() {
    Serial.begin(9600);

    // CS, RESET, DIO0
    LoRa.setPins(10, 9, 2);

    if (!LoRa.begin(915E6)) {
        Serial.println("LoRa initialization failed!");
        while (1);
    }

    // Match STM32 modem configuration
    LoRa.setSignalBandwidth(125E3);
    LoRa.setSpreadingFactor(7);
    LoRa.setCodingRate4(6);
    LoRa.setPreambleLength(8);
    LoRa.setSyncWord(0x12);
    LoRa.enableCrc();

    Serial.println("LoRa receiver ready!");
}

void loop() {

    int packetSize = LoRa.parsePacket();

    if (packetSize > 0) {

        Serial.print("Received: ");

        while (LoRa.available()) {
            Serial.print((char)LoRa.read());
        }

        Serial.println();

        Serial.print("RSSI: ");
        Serial.println(LoRa.packetRssi());

        Serial.print("SNR: ");
        Serial.println(LoRa.packetSnr());

        // Allow STM32 to switch to RX mode
        delay(100);

        // Transmit acknowledgement
        LoRa.beginPacket();
        LoRa.print("ACK");
        LoRa.endPacket();

        Serial.println("Transmitted: ACK");
    }
}
