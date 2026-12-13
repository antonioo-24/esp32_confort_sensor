#include <Adafruit_AHTX0.h>
#include <Wire.h>
#include "config/board_config.h"
#include "config/common_res.h"
#include "tasks/screen/screen_task.h"
#include "tasks/ambiental/ambiental_task.h"
#include "tasks/mqtt/mqtt_task.h"

QueueHandle_t xQueueScreen = NULL;
QueueHandle_t xQueueMqtt = NULL;
TaskHandle_t ScreenTaskHandle = NULL;
TaskHandle_t AmbientalTaskHandle = NULL;
TaskHandle_t MqttTaskHandle = NULL;

const int BUZZER_PIN = 0;
const int LED_PIN = 8;
const int PIR_PIN = 10;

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
    Serial.begin(115200);
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    // digitalWrite(LED_PIN, LOW);

    // pinMode(LED_PIN, OUTPUT);
    // pinMode(PIR_PIN, INPUT);
    // pinMode(BUZZER_PIN, OUTPUT);
    xQueueScreen = xQueueCreate(1, sizeof(temp_hum_obj_t));
    xQueueMqtt = xQueueCreate(1, sizeof(temp_hum_obj_t));
    if (xQueueScreen == NULL || xQueueMqtt == NULL) {
        Serial.println("Could not create data queues");
        return;
    }

    xTaskCreateUniversal(vTaskScreen, "Screen Task", 4096, NULL, 2, &ScreenTaskHandle, 0);
    xTaskCreateUniversal(vTaskAmbiental, "Ambiental Task", 4096, NULL, 2, &AmbientalTaskHandle, 0);
    xTaskCreateUniversal(vTaskMqtt, "MQTT Task", 6144, NULL, 2, &MqttTaskHandle, 0);
}

void loop() {
    vTaskDelete(NULL);
}
