#include "config/board_config.h"
#include "config/common_res.h"
#include <Adafruit_AHTX0.h>
#include <Wire.h>
#include "ambiental_task.h"

#define AHT_I2C_ADDR 0x38
Adafruit_AHTX0 aht;

extern QueueHandle_t xQueue1;
static temp_hum_obj_t ambient_data;

static void task_setup();
static void readAHT();

static uint32_t meditions = 0;

void vTaskAmbiental(void *parameter){
    task_setup();
    for (;;){
        readAHT();
        delay(3000);
    }
}

static void readAHT(){
    sensors_event_t humidity, temp;
    uint8_t result = 0;
    Serial.println("Reading. . .");
    result = aht.getEvent(&humidity, &temp);

    if (result){
        ambient_data.humidity = humidity.relative_humidity;
        ambient_data.mean_hum = ((ambient_data.mean_hum * meditions) + ambient_data.humidity) / (meditions + 1);
        ambient_data.temperature = temp.temperature;
        ambient_data.mean_temp = ((ambient_data.mean_temp * meditions) + ambient_data.temperature) / (meditions + 1);
        meditions++;

        xQueueSend(xQueue1, &ambient_data, 0);
        Serial.print("Temperature: "); Serial.print(ambient_data.temperature); Serial.println(" ºC");
        Serial.print("Humidity: "); Serial.print(ambient_data.humidity); Serial.println("% rH");
    }
}

static void task_setup(){
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    ambient_data.humidity = 0;
    ambient_data.mean_hum = 0;
    ambient_data.temperature = 0;
    ambient_data.mean_temp = 0;

    if (! aht.begin()) {
        while (1){
            Serial.println("Could not find AHT? Check wiring");
            delay(1010);
        }
    }
}