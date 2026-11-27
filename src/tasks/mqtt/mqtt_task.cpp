#include <WiFi.h>
#include <PubSubClient.h>

#include "config/common_res.h"
#include "config/mqtt_config.h"
#include "mqtt_task.h"

extern QueueHandle_t xQueueMqtt;

namespace {
constexpr unsigned long CONNECTION_RETRY_MS = 5000;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
temp_hum_obj_t ambientData;
bool hasPendingData = false;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMqttAttempt = 0;

bool publishAmbientData(const temp_hum_obj_t &data) {
    if (!mqttClient.connected()) {
        return false;
    }

    char payload[160];
    snprintf(payload, sizeof(payload),
             "{\"temperature\":%.2f,\"humidity\":%.2f,"
             "\"mean_temperature\":%.2f,\"mean_humidity\":%.2f}",
             data.temperature, data.humidity, data.mean_temp, data.mean_hum);

    if (mqttClient.publish(MQTT_TOPIC, payload)) {
        Serial.print("[MQTT] Published to ");
        Serial.println(MQTT_TOPIC);
        return true;
    } else {
        Serial.println("[MQTT] Publish failed");
        return false;
    }
}
}

void vTaskMqtt(void *parameter) {
    (void)parameter;

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWiFiAttempt = millis();
    mqttClient.setServer(MQTT_SERVER, MQTT_PORT);

    for (;;) {
        const unsigned long now = millis();

        if (WiFi.status() != WL_CONNECTED) {
            if (now - lastWiFiAttempt >= CONNECTION_RETRY_MS) {
                Serial.println("[MQTT] Connecting to WiFi...");
                WiFi.disconnect();
                WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
                lastWiFiAttempt = now;
            }
        } else {
            if (!mqttClient.connected() &&
                now - lastMqttAttempt >= CONNECTION_RETRY_MS) {
                Serial.println("[MQTT] Connecting to broker...");
                if (mqttClient.connect("esp32-confort-sensor",
                                       MQTT_USER, MQTT_PASSWORD)) {
                    Serial.println("[MQTT] Connected");
                } else {
                    Serial.print("[MQTT] Connection failed, state: ");
                    Serial.println(mqttClient.state());
                }
                lastMqttAttempt = now;
            }

            if (mqttClient.connected()) {
                mqttClient.loop();
            }
        }

        if (xQueueReceive(xQueueMqtt, &ambientData, pdMS_TO_TICKS(1000)) == pdTRUE) {
            hasPendingData = true;
        }

        if (hasPendingData && mqttClient.connected() &&
            publishAmbientData(ambientData)) {
            hasPendingData = false;
        }
    }
}
