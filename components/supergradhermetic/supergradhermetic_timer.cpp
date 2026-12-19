#include "supergradhermetic.h"

namespace esphome::supergradhermetic {

static const char *const TAG = "supergradhermetic.timer";



// Timers

#define SGH_XTIMER_CREATE_WAIT_PERIOD       (10)
#define SGH_XTIMER_WAIT_CMD_PERIOD          (20)
#define SGH_XTIMER_RESOLUTION               (1U)      // 1ms
#define SGH_ESP_TIMER_RESOLUTION            (1000U)   // 1us


typedef struct SghTimerCallback_s
{
    TimerCallback_t callback;
    void* arg;
} SghTimerCallback_t;

typedef struct SghTimerHandle_s
{
    TimerMode mode;
    TimerHandle_t xtimer;
    SghTimerCallback_t xtimer_args;
#ifdef USE_ESP32
    esp_timer_handle_t esp_timer;
#endif
    std::atomic_bool periodic;
    time_t duration;
} SghTimerHandle_t;


static void
xTimerCallback(
        TimerHandle_t pxTimer )
{
    SghTimerCallback_t* timer = (SghTimerCallback_t*) pvTimerGetTimerID(pxTimer);
    if (timer != nullptr) {
        timer->callback(timer->arg);
    }
}


SghTimerHandle_t*
TimerCreate(
        const char* const timerName,
        TimerMode mode,
        bool periodic,
        TimerCallback_t callback,
        void* arg)
{
    SghTimerHandle_t* timerHandle = new SghTimerHandle_t;

    if (mode == TimerMode::XTIMER) {
        if (timerHandle == nullptr) {
            goto out;
        }
        timerHandle->xtimer_args.callback = callback;
        timerHandle->xtimer_args.arg = arg;

        timerHandle->xtimer = xTimerCreate(
                timerName,
                pdMS_TO_TICKS(SGH_XTIMER_CREATE_WAIT_PERIOD),
                periodic ? pdTRUE : pdFALSE,
                &timerHandle->xtimer_args,
                xTimerCallback);
        if (timerHandle->xtimer == nullptr) {
            goto clean;
        }
#ifdef USE_ESP32
    } else if (mode == TimerMode::ESP_TIMER) {
        esp_err_t ret = ESP_OK;
        const esp_timer_create_args_t timer_args = {
            .callback = callback,
            /* argument specified here will be passed to timer callback function */
            .arg = arg,
            // .dispatch_method = ESP_TIMER_ISR,
            .name = timerName
        };
        if (timerHandle == nullptr) {
            goto out;
        }
        ret = esp_timer_create(
                &timer_args,
                &timerHandle->esp_timer);
        if (ret != ESP_OK ) {
            goto clean;
        }
#endif
    } else {
        ESP_LOGE(TAG, "Invalid timer mode");
        goto clean;
    }

    timerHandle->mode = mode;
    timerHandle->periodic = periodic;
    timerHandle->duration = 0;

out:
    return timerHandle;

clean:
    delete timerHandle;
    timerHandle = nullptr;
    goto out;
}

void
TimerDelete(
        SghTimerHandle_t* timerHandle)
{
    if (timerHandle == nullptr) {
        goto out;
    }

    if (timerHandle->mode == TimerMode::XTIMER) {
        if (timerHandle->xtimer) {
            xTimerStop(
                timerHandle->xtimer,
                pdMS_TO_TICKS(SGH_XTIMER_WAIT_CMD_PERIOD));
            xTimerDelete(
                timerHandle->xtimer,
                pdMS_TO_TICKS(SGH_XTIMER_WAIT_CMD_PERIOD));
            timerHandle->xtimer = nullptr;
        }
#ifdef USE_ESP32
    } else if (timerHandle->mode == TimerMode::ESP_TIMER) {
        if (timerHandle->esp_timer) {
            esp_timer_stop(timerHandle->esp_timer);
            esp_timer_delete(timerHandle->esp_timer);
            timerHandle->esp_timer = nullptr;
        }
#endif
    } else {
        ESP_LOGE(TAG, "Invalid timer mode");
        goto clean;
    }

clean:
    delete timerHandle;
    timerHandle = nullptr;

out:
    return;
}

void
TimerStart(
        SghTimerHandle_t* timerHandle,
        time_t duration)
{
    if (timerHandle == nullptr) {
        goto out;
    }

    if (timerHandle->mode == TimerMode::XTIMER) {
        if (timerHandle->xtimer) {
            STATIC_VAR_REINIT(BaseType_t, ret, pdFALSE);
            // ESP_LOGI(TAG, "xTimerStop");
            ret = xTimerStop(
                    timerHandle->xtimer,
                    pdMS_TO_TICKS(SGH_XTIMER_WAIT_CMD_PERIOD));
            if (ret != pdPASS) {
                ESP_LOGE(TAG, "Failed to stop timer");
            }
            if (duration != timerHandle->duration) {
                // ESP_LOGI(TAG, "xTimerChangePeriod");
                ret = xTimerChangePeriod(
                        timerHandle->xtimer,
                        pdMS_TO_TICKS(duration),
                        pdMS_TO_TICKS(SGH_XTIMER_WAIT_CMD_PERIOD));
                if (ret == pdPASS) {
                    timerHandle->duration = duration;
                } else {
                    ESP_LOGE(TAG, "Failed to change timer period");
                }
            }
            // ESP_LOGI(TAG, "xTimerStart");
            ret = xTimerStart(
                    timerHandle->xtimer,
                    pdMS_TO_TICKS(SGH_XTIMER_WAIT_CMD_PERIOD));
            if (ret != pdPASS) {
                ESP_LOGE(TAG, "Failed to start timer");
            }
            // ESP_LOGI(TAG, "xTimerStart OK");
        }
#ifdef USE_ESP32
    } else if (timerHandle->mode == TimerMode::ESP_TIMER) {
        if (timerHandle->esp_timer) {
            esp_timer_stop(timerHandle->esp_timer);
            if (timerHandle->periodic) {
                esp_timer_start_periodic(
                        timerHandle->esp_timer,
                        duration * SGH_ESP_TIMER_RESOLUTION);
            } else {
                esp_timer_start_once(
                        timerHandle->esp_timer,
                        duration * SGH_ESP_TIMER_RESOLUTION);
            }
        }
#endif
    } else {
        ESP_LOGE(TAG, "Invalid timer mode");
        goto out;
    }

out:
    return;
}

void
TimerStartFromIsr(
        SghTimerHandle_t* timerHandle,
        time_t duration,
        bool* yield)
{
    if (timerHandle == nullptr) {
        goto out;
    }

    if (timerHandle->mode == TimerMode::XTIMER) {
        if (timerHandle->xtimer) {
            BaseType_t ret = pdFALSE;
            BaseType_t xHigherPriorityTaskWoken = pdFALSE;
            ret = xTimerStopFromISR(
                    timerHandle->xtimer,
                    &xHigherPriorityTaskWoken);
            if (ret != pdPASS) {
                // Note: ESP_LOGE not allowed in ISR context
            }
            if ( xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
                *yield = true;
                // portYIELD_FROM_ISR();
            }
            if (duration != timerHandle->duration) {
                xHigherPriorityTaskWoken = pdFALSE;
                ret = xTimerChangePeriodFromISR(
                        timerHandle->xtimer,
                        pdMS_TO_TICKS(duration),
                        &xHigherPriorityTaskWoken);
                if (ret == pdPASS) {
                    timerHandle->duration = duration;
                } else {
                    // Note: ESP_LOGE not allowed in ISR context
                }
                if (xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
                    *yield = true;
                    // portYIELD_FROM_ISR();
                }
            }
            xHigherPriorityTaskWoken = pdFALSE;
            ret = xTimerStartFromISR(
                    timerHandle->xtimer,
                    &xHigherPriorityTaskWoken);
            if (ret != pdPASS) {
                // Note: ESP_LOGE not allowed in ISR context
            }
            if (xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
                *yield = true;
                // portYIELD_FROM_ISR();
            }
        }
#ifdef USE_ESP32
    } else if (timerHandle->mode == TimerMode::ESP_TIMER) {
        if (timerHandle->esp_timer) {
            esp_timer_stop(timerHandle->esp_timer);
            if (timerHandle->periodic) {
                esp_timer_start_periodic(
                        timerHandle->esp_timer,
                        duration);
            } else {
                esp_timer_start_once(
                        timerHandle->esp_timer,
                        duration);
            }
        }
#endif
    } else {
        ESP_LOGE(TAG, "Invalid timer mode");
        goto out;
    }

out:
    return;
}

void
TimerStop(
        SghTimerHandle_t* timerHandle)
{
    if (timerHandle == nullptr) {
        goto out;
    }

    if (timerHandle->mode == TimerMode::XTIMER) {
        if (timerHandle->xtimer) {
            STATIC_VAR_REINIT(BaseType_t, ret, pdFALSE);
            ret = xTimerStop(
                    timerHandle->xtimer,
                    0);
            if (ret != pdPASS) {
                ESP_LOGE(TAG, "Failed to stop timer");
            }
        }
#ifdef USE_ESP32
    } else if (timerHandle->mode == TimerMode::ESP_TIMER) {
        if (timerHandle->esp_timer) {
            esp_timer_stop(timerHandle->esp_timer);
        }
#endif
    } else {
        ESP_LOGE(TAG, "Invalid timer mode");
        goto out;
    }

out:
    return;
}

void
TimerStopFromIsr(
        SghTimerHandle_t* timerHandle,
        bool* yield)
{
    if (timerHandle == nullptr) {
        goto out;
    }

    if (timerHandle->mode == TimerMode::XTIMER) {
        if (timerHandle->xtimer) {
            BaseType_t ret = pdFALSE;
            BaseType_t xHigherPriorityTaskWoken = pdFALSE;
            ret = xTimerStopFromISR(
                    timerHandle->xtimer,
                    &xHigherPriorityTaskWoken);
            if (ret != pdPASS) {
                // Note: ESP_LOGE not allowed in ISR context
            }
            if (xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
                *yield = true;
                // portYIELD_FROM_ISR();
            }
        }
#ifdef USE_ESP32
    } else if (timerHandle->mode == TimerMode::ESP_TIMER) {
        if (timerHandle->esp_timer) {
            esp_timer_stop(timerHandle->esp_timer);
        }
#endif
    } else {
        ESP_LOGE(TAG, "Invalid timer mode");
        goto out;
    }

out:
    return;
}


}  // namespace esphome::supergradhermetic
