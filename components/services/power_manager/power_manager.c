#include "power_manager.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "event_bus.h"
#include "time_service.h"
#include "esp_sleep.h"
#include "driver/gpio.h"

#define IDLE_TIMEOUT_S 10
#define SLEEP_TIMEOUT_S 30

static const char* TAG = "power_manager";
static power_state_t s_state = PWR_ACTIVE;
static int s_idle_seconds = 0;

static const char* power_state_name(power_state_t state)
{
    switch (state)
    {
        case PWR_ACTIVE: return "ACTIVE";
        case PWR_IDLE:   return "IDLE";
        case PWR_SLEEP:  return "SLEEP";
        default:         return "UNKNOWN";
    }
}

static const char* wakeup_cause_name(esp_sleep_wakeup_cause_t cause)
{
    switch(cause)
    {
        case ESP_SLEEP_WAKEUP_GPIO: return "GPIO";
        case ESP_SLEEP_WAKEUP_TIMER: return "TIMER";
        case ESP_SLEEP_WAKEUP_EXT0: return "EXT0";
        case ESP_SLEEP_WAKEUP_EXT1:      return "EXT1";
        case ESP_SLEEP_WAKEUP_UART:      return "UART";
        case ESP_SLEEP_WAKEUP_UNDEFINED: return "UNDEFINED";
        default:                         return "OTHER";
    }
}
static void set_state(power_state_t new_state)
{
    if (new_state == s_state) return;

    power_state_t old_state = s_state;
    ESP_LOGI(TAG, "%s -> %s", power_state_name(old_state), power_state_name(new_state));
    s_state = new_state;

    if (new_state == PWR_SLEEP)
    {
        esp_err_t err = time_service_stop_tick();
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
        {
            ESP_LOGE(TAG, "Failed to stop tick timer: %s", esp_err_to_name(err));
        }
    }
    else if (new_state == PWR_ACTIVE && old_state == PWR_SLEEP)
    {
        esp_err_t err = time_service_start_tick();
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
        {
            ESP_LOGE(TAG, "Failed to start tick timer: %s", esp_err_to_name(err));
        }
    }

    event_bus_post(EVT_STATE_CHANGED, (int32_t)new_state);
}

static void power_task(void* arg)
{
    QueueHandle_t q = (QueueHandle_t)arg;
    app_event_t evt;

    for (;;)
    {
        if (xQueueReceive(q, &evt, portMAX_DELAY) == pdTRUE)
        {
            if (evt.type == EVT_TIME_TICK)
            {
                s_idle_seconds++;
                if (s_state == PWR_ACTIVE && s_idle_seconds >= IDLE_TIMEOUT_S)
                    set_state(PWR_IDLE);
                else if (s_state == PWR_IDLE && s_idle_seconds >= SLEEP_TIMEOUT_S)
                    {
                        set_state(PWR_SLEEP);
                        
                        vTaskDelay(pdMS_TO_TICKS(100));
                        ESP_LOGI(TAG, "Entering light sleep...");
                        ESP_ERROR_CHECK(gpio_wakeup_enable(GPIO_NUM_0, GPIO_INTR_LOW_LEVEL));
                        ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());

                        esp_light_sleep_start();

                        ESP_ERROR_CHECK(gpio_wakeup_disable(GPIO_NUM_0));
                        ESP_ERROR_CHECK(gpio_set_intr_type(GPIO_NUM_0, GPIO_INTR_ANYEDGE));
                        
                        esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
                        ESP_LOGI(TAG, "Woke up from light sleep (cause: %s [%d])", wakeup_cause_name(cause), (int) cause);
                        s_idle_seconds = 0;
                        set_state(PWR_ACTIVE);
                    }
            }
            else if (evt.type == EVT_BUTTON_SHORT || evt.type == EVT_BUTTON_LONG)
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

    if (power_manager_q == NULL)
    {
        ESP_LOGE(TAG, "Subscription to event_bus could not be completed");
        return ESP_FAIL;
    }

    BaseType_t res = xTaskCreate(power_task, "power_task", 4096, power_manager_q, 5, NULL);
    if (res != pdPASS)
    {
        ESP_LOGE(TAG, "Error creating power_task: %d", (int)res);
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}