#include "config/board_config.h"
#include "config/common_res.h"

#ifdef SHT31X
    #include <Adafruit_SHT31.h>
    #define SHT31_I2C_ADDR 0x44
#else
    #include <Adafruit_AHTX0.h>
    #define AHT_I2C_ADDR 0x38
#endif

#include <Wire.h>
#include "ambiental_task.h"

#ifdef SHT31X
    Adafruit_SHT31 sht31 = Adafruit_SHT31();
#else
    Adafruit_AHTX0 aht;
#endif

extern QueueHandle_t xQueueScreen;
extern QueueHandle_t xQueueMqtt;
static temp_hum_obj_t ambient_data;

static void task_setup();
#ifdef SHT31X
    static void readSHT31X();
#else
    static void readAHT();
#endif

static uint64_t meditions = 0;

void vTaskAmbiental(void *parameter){
    task_setup();
    for (;;){
        #ifdef SHT31X
            readSHT31X();
        #else
            readAHT();
        #endif
        delay(10000);
    }
}

#ifndef SHT31X
static void readAHT(){
    sensors_event_t humidity, temp;
    Serial.println("Reading. . .");
    const uint8_t result = aht.getEvent(&humidity, &temp);

    if (result){
        ambient_data.humidity = humidity.relative_humidity;
        ambient_data.mean_hum = ((ambient_data.mean_hum * meditions) + ambient_data.humidity) / (meditions + 1);
        ambient_data.temperature = temp.temperature;
        ambient_data.mean_temp = ((ambient_data.mean_temp * meditions) + ambient_data.temperature) / (meditions + 1);
        ambient_data.timestamp = currentEpochOrZero();
        meditions++;

        xQueueOverwrite(xQueueScreen, &ambient_data);
        xQueueOverwrite(xQueueMqtt, &ambient_data);
        Serial.print("Temperature: "); Serial.print(ambient_data.temperature); Serial.println(" ºC");
        Serial.print("Humidity: "); Serial.print(ambient_data.humidity); Serial.println("% rH");
    }
}
#endif

#ifdef SHT31X
static void readSHT31X(){
    Serial.println("Reading. . .");

    float temperature = sht31.readTemperature();
    float humidity = sht31.readHumidity();

    // Comprobar si las lecturas son válidas
    if (!isnan(temperature) && !isnan(humidity)) {

        ambient_data.humidity = humidity;

        ambient_data.mean_hum =
            ((ambient_data.mean_hum * meditions) + ambient_data.humidity)
            / (meditions + 1);

        ambient_data.temperature = temperature;

        ambient_data.mean_temp =
            ((ambient_data.mean_temp * meditions) + ambient_data.temperature)
            / (meditions + 1);

        ambient_data.timestamp = currentEpochOrZero();

        meditions++;

        xQueueOverwrite(xQueueScreen, &ambient_data);
        xQueueOverwrite(xQueueMqtt, &ambient_data);

        Serial.print("Temperature: ");
        Serial.print(ambient_data.temperature);
        Serial.println(" ºC");

        Serial.print("Humidity: ");
        Serial.print(ambient_data.humidity);
        Serial.println("% rH");

    } else {
        Serial.println("Error reading SHT31 sensor");
    }
}
#endif

static void task_setup(){
    ambient_data.humidity = 0;
    ambient_data.mean_hum = 0;
    ambient_data.temperature = 0;
    ambient_data.mean_temp = 0;
    ambient_data.timestamp = 0;
    
    #ifdef SHT31X
        sht31.begin();
        uint8_t initalized = sht31.begin(SHT31_I2C_ADDR);
        if (!initalized) {
            while (1) {
                Serial.println("Could not find SHT31! Check wiring");
                delay(1010);
            }
        }
    #else
        uint8_t initalized = aht.begin();
        if (! initalized) {
            while (1){
                Serial.println("Could not find AHT? Check wiring");
                delay(1010);
            }
        }
    #endif
}
