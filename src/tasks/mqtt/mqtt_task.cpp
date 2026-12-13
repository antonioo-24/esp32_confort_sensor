#include <WiFi.h>
#include <PubSubClient.h>
#include <LittleFS.h>

#include "config/common_res.h"
#include "config/mqtt_config.h"
#include "mqtt_task.h"

extern QueueHandle_t xQueueMqtt;

namespace {
constexpr unsigned long CONNECTION_RETRY_MS = 5000;
constexpr char BACKLOG_PATH[] = "/backlog.bin";
constexpr char BACKLOG_TMP_PATH[] = "/backlog.tmp";
constexpr size_t MIN_FREE_BYTES = 8192;

struct BacklogRecord {
    uint32_t timestamp;
    float temperature;
    float humidity;
};

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
bool ntpStarted = false;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMqttAttempt = 0;

void formatTimestamp(uint32_t timestamp, char *out, size_t size) {
    if (timestamp == 0) {
        snprintf(out, size, "null");
    } else {
        snprintf(out, size, "%lu", (unsigned long)timestamp);
    }
}

void buildPayload(const temp_hum_obj_t &data, char *payload, size_t size) {
    char timestamp[16];
    formatTimestamp(data.timestamp, timestamp, sizeof(timestamp));

    snprintf(payload, size,
             "{\"timestamp\":%s,\"temperature\":%.2f,\"humidity\":%.2f,"
             "\"mean_temperature\":%.2f,\"mean_humidity\":%.2f}",
             timestamp, data.temperature, data.humidity, data.mean_temp, data.mean_hum);
}

void buildBacklogPayload(const BacklogRecord &record, char *payload, size_t size) {
    char timestamp[16];
    formatTimestamp(record.timestamp, timestamp, sizeof(timestamp));

    snprintf(payload, size,
             "{\"timestamp\":%s,\"temperature\":%.2f,\"humidity\":%.2f}",
             timestamp, record.temperature, record.humidity);
}

bool appendToBacklog(const temp_hum_obj_t &data) {
    if (LittleFS.totalBytes() - LittleFS.usedBytes() < MIN_FREE_BYTES) {
        Serial.println("[BACKLOG] Storage full, reading discarded");
        return false;
    }

    File file = LittleFS.open(BACKLOG_PATH, FILE_APPEND);
    if (!file) {
        Serial.println("[BACKLOG] Could not open backlog file");
        return false;
    }

    const BacklogRecord record = {data.timestamp, data.temperature, data.humidity};
    file.write(reinterpret_cast<const uint8_t *>(&record), sizeof(record));
    file.close();
    Serial.println("[BACKLOG] Reading stored");
    return true;
}

bool flushBacklog() {
    if (!LittleFS.exists(BACKLOG_PATH)) {
        return true;
    }

    File in = LittleFS.open(BACKLOG_PATH, FILE_READ);
    File out = LittleFS.open(BACKLOG_TMP_PATH, FILE_WRITE);
    if (!in || !out) {
        in.close();
        out.close();
        return false;
    }

    bool allSent = true;
    unsigned int sent = 0;
    BacklogRecord record;
    while (in.read(reinterpret_cast<uint8_t *>(&record), sizeof(record)) == sizeof(record)) {
        if (allSent && mqttClient.connected()) {
            char payload[96];
            buildBacklogPayload(record, payload, sizeof(payload));
            if (mqttClient.publish(MQTT_TOPIC, payload)) {
                sent++;
                mqttClient.loop();
                continue;
            }
        }

        allSent = false;
        out.write(reinterpret_cast<const uint8_t *>(&record), sizeof(record));
    }
    in.close();
    out.close();

    if (allSent) {
        LittleFS.remove(BACKLOG_PATH);
        LittleFS.remove(BACKLOG_TMP_PATH);
    } else {
        LittleFS.rename(BACKLOG_TMP_PATH, BACKLOG_PATH);
    }

    Serial.printf("[BACKLOG] %u readings sent\n", sent);
    return allSent;
}
}

void vTaskMqtt(void *parameter) {
    (void)parameter;

    if (!LittleFS.begin(true)) {
        Serial.println("[BACKLOG] Could not mount LittleFS");
    }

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
            if (!ntpStarted) {
                configTzTime(TZ_INFO, NTP_SERVER);
                ntpStarted = true;
                Serial.println("[TIME] Synchronizing RTC with NTP");
            }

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
                flushBacklog();
            }
        }

        temp_hum_obj_t ambientData;
        if (xQueueReceive(xQueueMqtt, &ambientData, pdMS_TO_TICKS(1000)) == pdTRUE) {
            char payload[160];
            buildPayload(ambientData, payload, sizeof(payload));

            const bool sent = mqttClient.connected() &&
                              !LittleFS.exists(BACKLOG_PATH) &&
                              mqttClient.publish(MQTT_TOPIC, payload);
            if (sent) {
                Serial.print("[MQTT] Published to ");
                Serial.println(MQTT_TOPIC);
            } else {
                appendToBacklog(ambientData);
            }
        }
    }
}
