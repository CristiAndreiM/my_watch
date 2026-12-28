#include "board_config.h"
#include "sys_info.h"
#include "event_bus.h"
#include "button_driver.h"
#include "i2c_bus.h"
#include "time_service.h"
#include "rtc_driver.h"
#include "display_driver.h"
#include "watch_face.h"
#include "power_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_log.h"

static const char* TAG = "main";

static void ui_task(void* arg)
{
    power_state_t ui_state = PWR_ACTIVE;
    QueueHandle_t q = (QueueHandle_t)arg;
    app_event_t evt;
    struct tm now;
    
    for(;;)
    {
        if(xQueueReceive(q, &evt, portMAX_DELAY) == pdTRUE)
        {
            switch(evt.type)
            {
                case EVT_BOOT_DONE:
                    watch_face_init();
                    if(time_service_get_local(&now) == ESP_OK)
                    {
                        watch_face_update(&now);
                    }
                    break;

                case EVT_TIME_TICK:
                    if(ui_state == PWR_SLEEP)
                        break;

                    if(time_service_get_local(&now) == ESP_OK)
                    {
                        watch_face_update(&now);
                    }
                    break;
                case EVT_STATE_CHANGED:
                    ui_state = (power_state_t)evt.value;
                    switch(ui_state)
                    {
                        case PWR_SLEEP:
                            display_set_power(false);
                            break;
                        case PWR_ACTIVE:
                            display_set_power(true);
                            watch_face_set_color(WATCH_COLOR_GREEN);
                            watch_face_invalidate();
                            if(time_service_get_local(&now) == ESP_OK)
                            {
                                watch_face_update(&now);
                            }
                            break;
                        case PWR_IDLE:
                            watch_face_set_color(WATCH_COLOR_DARK_GREEN);
                            watch_face_invalidate();
                            if(time_service_get_local(&now) == ESP_OK)
                            {
                                watch_face_update(&now);
                            }
                            break;
                        default:
                            break;
                    }
                    break;
                default:
                    break;

            }
        }
    }
}

void app_main(void)
{
    event_bus_init();
    sys_info_print();

    QueueHandle_t ui_q = event_bus_subscribe("ui", 8);

    xTaskCreate(ui_task, "ui_task", 4096, ui_q, 4, NULL);


    ESP_ERROR_CHECK(i2c_bus_init(PIN_I2C_SDA, PIN_I2C_SCL));
    i2c_bus_scan();

    esp_err_t rtc_err = rtc_driver_init();
    if (rtc_err != ESP_OK)
        ESP_LOGW(TAG, "RTC init failed (%s), running without external RTC", esp_err_to_name(rtc_err));
    
    ESP_ERROR_CHECK(display_init());
    ESP_ERROR_CHECK(time_service_init());
    ESP_ERROR_CHECK(button_driver_init(PIN_BUTTON));
    ESP_ERROR_CHECK(power_manager_init());
    
    event_bus_post(EVT_BOOT_DONE, 0);
}
