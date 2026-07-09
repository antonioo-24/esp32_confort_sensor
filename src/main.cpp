#include <Adafruit_AHTX0.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "config/board_config.h"

#define AHT_I2C_ADDR 0x38
Adafruit_AHTX0 aht;

const int BUZZER_PIN = 0;
const int LED_PIN = 8;
const int PIR_PIN = 10;

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

void i2c_address_scanner(){
    byte error, address = 0x0;
    Serial.println("Searching i2c addresses");

    for (; address < 127; address++){
        Wire.beginTransmission(address);
        error = Wire.endTransmission();

        if (error == 0){
            Serial.print("I2C device found at address 0x");
            if (address < 16) Serial.print("0");
            Serial.println(address, HEX);
        }else{
            Serial.print("Error at address 0x");
            if (address < 16) Serial.print("0");
            Serial.println(address, HEX);
        }
        delay(100);
    }
}

void setup() {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Serial.begin(115200);

    u8g2.begin();
    u8g2.drawCircle(20, 20, 10);
    u8g2.setFont(u8g2_font_ncenB08_tr);
    delay(3000);
    if (! aht.begin()) {
        while (1){
            Serial.println("Could not find AHT? Check wiring");
            delay(1010);
        }
    }

    // digitalWrite(LED_PIN, LOW);

    // pinMode(LED_PIN, OUTPUT);
    // pinMode(PIR_PIN, INPUT);
    // pinMode(BUZZER_PIN, OUTPUT);

}

static uint8_t readAHT(float *aht_data){
    sensors_event_t humidity, temp;
    uint8_t result = 0;
    Serial.println("Reading. . .");
    result = aht.getEvent(&humidity, &temp);

    if (result){
        aht_data[0] = temp.temperature;
        aht_data[1] = humidity.relative_humidity;
    }

    return result;
}

void loop() {
    float ambient[2] = {};
    readAHT(ambient);

    Serial.print("Temperature: "); Serial.print(ambient[0]); Serial.println(" ºC");
    Serial.print("Humidity: "); Serial.print(ambient[1]); Serial.println("% rH");

    char line1[32] = {'\0'};
    char line2[32] = {'\0'};

    sprintf(line1, "Temperatura: %.2f ºC\0", ambient[0]);
    sprintf(line2, "  Humedad  : %.2f % \0", ambient[1]);

    u8g2.clearBuffer();
    u8g2.drawUTF8(0, 15, line1);
    u8g2.setCursor(0, 40);
    u8g2.print(line2);
    u8g2.sendBuffer();
    delay(5000);
}
// int pir = digitalRead(PIR_PIN);
// if (pir){
//     digitalWrite(BUZZER_PIN, 1);
// }else{
//     digitalWrite(BUZZER_PIN, 0);
// }
// Serial.print("Pir: ");Serial.println(pir);

// digitalWrite(LED_PIN, 0);
// delay(100);
// digitalWrite(LED_PIN, 1);
