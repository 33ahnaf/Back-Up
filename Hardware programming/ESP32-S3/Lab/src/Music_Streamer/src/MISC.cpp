#include "MISC.h"
#include <Arduino.h>
#include "esp_system.h"
#include "esp_heap_caps.h"

void get_HEAP_AND_STACK_info(void){
    Serial.printf("\n\nFree heap: %u bytes\n", ESP.getFreeHeap());
    Serial.printf("Free heap: %u\n", heap_caps_get_free_size(MALLOC_CAP_8BIT));
    Serial.printf("Largest block: %u\n\n", heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}

void xTask_printHighWaterMark(uint32_t milliseconds, uint32_t stack_size){
    static uint32_t last = 0;

    uint32_t water_mark = uxTaskGetStackHighWaterMark(NULL);
    uint32_t max_used = stack_size - water_mark;
    float water_mark_pct = (float)water_mark / (float)stack_size * 100.0;
    float max_used_pct = 100.0 - water_mark_pct;
    
    if(millis() - last > milliseconds){
        Serial.printf("\nMinimum free stack: %u bytes [%.2f%%]\tMax used stack: Max used stack: %u bytes [%.2f%%]\n",
        water_mark, water_mark_pct, max_used, max_used_pct);
        last = millis();
    }
}

void xTask_printHighWaterMark(TaskHandle_t xTask, uint32_t milliseconds, uint32_t stack_size){
    static uint32_t last = 0;

    uint32_t water_mark = uxTaskGetStackHighWaterMark(xTask);
    uint32_t max_used = stack_size - water_mark;
    float water_mark_pct = (float)water_mark / (float)stack_size * 100.0;
    float max_used_pct = 100.0 - water_mark_pct;

    if(millis() - last > milliseconds){
        Serial.printf("\nMinimum free stack: %u bytes [%.2f%%]\tMax used stack: Max used stack: %u bytes [%.2f%%]\n",
        water_mark, water_mark_pct, max_used, max_used_pct);
        last = millis();
    }
}