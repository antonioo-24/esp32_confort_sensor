#include "screen_task.h"
#include "config/board_config.h"
#include "config/common_res.h"
#include <U8g2lib.h>

#ifdef OLED042
    U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, -1, 6, 5);
#else
    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
#endif

extern QueueHandle_t xQueueScreen;
static temp_hum_obj_t ambiental_data;
static bool showHumidity = false;
static bool screenOn = true;

static void screen_setup();
static void write_to_screen();
#ifndef OLED042
static void draw_clock();
#endif

void vTaskScreen(void *parameter){
    screen_setup();
    delay(3000);

    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(POWER_BUTTON_PIN, INPUT_PULLUP);
    bool lastButton = digitalRead(BUTTON_PIN);
    unsigned long lastPress = 0;
    bool lastPowerButton = digitalRead(POWER_BUTTON_PIN);
    unsigned long lastPowerPress = 0;
    bool hasData = false;
    #ifndef OLED042
    int lastMinute = -1;
    #endif

    for (;;){
        if (xQueueReceive(xQueueScreen, &ambiental_data, pdMS_TO_TICKS(50)) == pdTRUE){
            hasData = true;
            Serial.printf("[SCREEN] Temperature: %f \r\n", ambiental_data.temperature);
            Serial.printf("[SCREEN] Humidity: %f \r\n", ambiental_data.humidity);
            write_to_screen();
        }

        #ifndef OLED042
        const time_t now = currentEpochOrZero();
        if (hasData && now != 0){
            struct tm timeinfo;
            localtime_r(&now, &timeinfo);
            if (timeinfo.tm_min != lastMinute){
                lastMinute = timeinfo.tm_min;
                write_to_screen();
            }
        }
        #endif

        const bool button = digitalRead(BUTTON_PIN);
        if (lastButton == HIGH && button == LOW && millis() - lastPress > 200){
            lastPress = millis();
            showHumidity = !showHumidity;
            if (hasData){
                write_to_screen();
            }
        }
        lastButton = button;

        const bool powerButton = digitalRead(POWER_BUTTON_PIN);
        if (lastPowerButton == HIGH && powerButton == LOW && millis() - lastPowerPress > 200){
            lastPowerPress = millis();
            screenOn = !screenOn;
            u8g2.setPowerSave(!screenOn);
            if (screenOn && hasData){
                write_to_screen();
            }
        }
        lastPowerButton = powerButton;
    }
}

static void screen_setup(){
    u8g2.begin();
    #ifdef OLED042
    u8g2.setFont(u8g2_font_open_iconic_all_4x_t);
    #else
    u8g2.setFont(u8g2_font_courB08_tf);
    #endif
    u8g2.drawUTF8(0, 0, "HOLA");
    if (xQueueScreen == NULL){
        while(1) delay(2000);
    }
}

static void write_to_screen(){
    if (!screenOn){
        return;
    }

    char line1[32] = {'\0'};
    char line2[32] = {'\0'};

    #ifdef OLED042
    if (showHumidity){
        snprintf(line1, sizeof(line1), "Hum  %.1f%%", ambiental_data.humidity);
        snprintf(line2, sizeof(line2), "Mean %.1f%%", ambiental_data.mean_hum);
    } else {
        snprintf(line1, sizeof(line1), "Temp %.1fºC", ambiental_data.temperature);
        snprintf(line2, sizeof(line2), "Mean %.1fºC", ambiental_data.mean_temp);
    }

    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_8x13_tf);
    u8g2.drawUTF8(0, 14, line1);
    u8g2.drawUTF8(0, 32, line2);
    u8g2.sendBuffer();
    #else
    char line3[32] = {'\0'};
    if (showHumidity){
        snprintf(line1, sizeof(line1), "Humedad");
        snprintf(line2, sizeof(line2), "Actual: %.2f %%rH", ambiental_data.humidity);
        snprintf(line3, sizeof(line3), "Media:  %.2f %%rH", ambiental_data.mean_hum);
    } else {
        snprintf(line1, sizeof(line1), "Temperatura");
        snprintf(line2, sizeof(line2), "Actual: %.2fºC", ambiental_data.temperature);
        snprintf(line3, sizeof(line3), "Media:  %.2fºC", ambiental_data.mean_temp);
    }

    u8g2.clearBuffer();
    u8g2.drawUTF8(0, 14, line1);
    u8g2.drawUTF8(0, 34, line2);
    u8g2.drawUTF8(0, 54, line3);
    draw_clock();
    u8g2.sendBuffer();
    #endif
}

#ifndef OLED042
static void draw_clock(){
    char timeText[8] = {'\0'};
    const time_t now = currentEpochOrZero();
    if (now == 0){
        snprintf(timeText, sizeof(timeText), "--:--");
    } else {
        struct tm timeinfo;
        localtime_r(&now, &timeinfo);
        strftime(timeText, sizeof(timeText), "%H:%M", &timeinfo);
    }
    const int x = u8g2.getDisplayWidth() - u8g2.getUTF8Width(timeText);
    u8g2.drawUTF8(x, 8, timeText);
}
#endif
