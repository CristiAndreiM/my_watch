#include "power_manager.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "event_bus.h"

static const char* TAG = "power_manager";
static power_state_t s_state = PWR_ACTIVE;
static int s_idle_seconds = 0;

static void set_state(power_state_t new_state)
{
    if(new_state == s_state) return;
    ESP_LOGI(TAG, "%d -> %d", s_state, new_state);
    s_state = new_state;
    event_bus_post(EVT_STATE_CHANGED, (int32_t)new_state);
}

static void power_task(void* arg){
    QueueHandle_t q = (QueueHandle_t)arg;
    app_event_t evt;

    for(;;)
    {
        if(xQueueReceive(q, &evt, portMAX_DELAY) == pdTRUE)
        {
            if(evt.type == EVT_TIME_TICK)
            {
                s_idle_seconds++;
                if(s_state == PWR_ACTIVE && s_idle_seconds >= 10)
                    set_state(PWR_IDLE);
                else if(s_state == PWR_IDLE && s_idle_seconds >= 30)
                        set_state(PWR_SLEEP);
            }
            else if(evt.type == EVT_BUTTON_SHORT)
            {
                s_idle_seconds = 0;
                set_state(PWR_ACTIVE);
            }
        }
    }
}

esp_err_t power_manager_init(void)
{
    QueueHandle_t power_manager_q = event_bus_subscribe("power_manager", 8);

    if(power_manager_q == NULL)
    {
        ESP_LOGE(TAG, "Subscription to event_bus could not be completed");
        return ESP_FAIL;
    }

    BaseType_t res = xTaskCreate(power_task, "power_task", 4096, power_manager_q, 5, NULL);
    if(res != pdPASS)
    {
        ESP_LOGE(TAG, "Error creating power_task: %d", (int)res);
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}