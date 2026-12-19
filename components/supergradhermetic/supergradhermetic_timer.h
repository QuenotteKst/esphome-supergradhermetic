#pragma once

// Namespace forward declaration
#define NS_FWD_DECL(_NS, _FWD_DECL) namespace _NS { _FWD_DECL; };

namespace esphome::supergradhermetic {

// Timers

typedef struct SghTimerHandle_s SghTimerHandle_t;
typedef void (*TimerCallback_t)( void* arg );


// Timer mode
enum class TimerMode : uint32_t
{
    XTIMER = 0x00,
    ESP_TIMER = 0x01
};


SghTimerHandle_t*
TimerCreate(
        const char* const timerName,
        TimerMode mode,
        bool periodic,
        TimerCallback_t callback,
        void* arg);

void
TimerDelete(
        SghTimerHandle_t* timerHandle);

void
TimerStart(
        SghTimerHandle_t* timerHandle,
        time_t duration);

void
TimerStartFromIsr(
        SghTimerHandle_t* timerHandle,
        time_t duration,
        bool* yield);

void
TimerStop(
        SghTimerHandle_t* timerHandle);

void
TimerStopFromIsr(
        SghTimerHandle_t* timerHandle,
        bool* yield);

}  // namespace esphome::supergradhermetic
