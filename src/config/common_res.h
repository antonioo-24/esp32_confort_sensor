#pragma once

#include <time.h>

typedef struct{
    float humidity;
    float mean_hum;
    float temperature;
    float mean_temp;
    uint32_t timestamp;

} temp_hum_obj_t;

inline uint32_t currentEpochOrZero(){
    const time_t now = time(nullptr);
    return now >= 1700000000 ? (uint32_t)now : 0;
}
