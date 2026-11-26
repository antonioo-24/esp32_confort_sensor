#include "screen_task.h"
#include "config/common_res.h"
#include <U8g2lib.h>

#ifdef OLED042
    U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, -1, 6, 5);
#else
    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
#endif

extern QueueHandle_t xQueue1;
static temp_hum_obj_t ambiental_data;

static void screen_setup();
static void write_to_screen();

void vTaskScreen(void *parameter){
    screen_setup();
    delay(3000);

    for (;;){
        while (xQueueReceive(xQueue1, &ambiental_data, 0) != pdTRUE){
            delay(300);
        }

        Serial.printf("[SCREEN] Temperature: %f \r\n", ambiental_data.temperature);
        Serial.printf("[SCREEN] Humidity: %f \r\n", ambiental_data.humidity);
        write_to_screen();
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
    if (xQueue1 == NULL){
        while(1) delay(2000);
    }
}

static void write_to_screen(){
    char line1[32] = {'\0'};
    char line2[32] = {'\0'};
    char line3[32] = {'\0'};
    char line4[32] = {'\0'};

    sprintf(line1, "Temperatura: %.2fºC", ambiental_data.temperature);
    sprintf(line2, "   media: %.2fºC", ambiental_data.mean_temp);
    sprintf(line3, "Humedad: %.2f %%rH", ambiental_data.humidity);
    sprintf(line4, "   media: %.2f %%rH", ambiental_data.mean_hum);
 
    u8g2.clearBuffer();
    u8g2.drawUTF8(0, 10, line1);
    u8g2.drawUTF8(0, 25, line2);

    u8g2.drawUTF8(0, 40, line3);
    u8g2.drawUTF8(0, 55, line4);

    u8g2.sendBuffer();
}