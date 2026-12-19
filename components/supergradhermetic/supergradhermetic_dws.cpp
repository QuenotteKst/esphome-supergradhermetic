#include "supergradhermetic.h"

namespace esphome::supergradhermetic {

static const char *const TAG = "supergradhermetic.dws";

// Door Window Sensor
void
IRAM_ATTR
SuperGradhermetic::dws_detect_isr(
        SuperGradhermetic* sgh)
{
    bool yield_isr = false;
    bool expected_isr_change = false;

    // ESP_DRAM_LOGI(TAG, "dws_detect_isr");

    if (sgh->dws_detect_isr_change_.compare_exchange_strong(expected_isr_change, true)) {
        TimerStartFromIsr(
                sgh->dws_timer_,
                DW_SENSOR_ISR_THRESHOLD,
                &yield_isr);
    }

    if (yield_isr) {
        portYIELD_FROM_ISR();
    }
}

void
IRAM_ATTR
SuperGradhermetic::dws_tamper_isr(
        SuperGradhermetic* sgh)
{
    bool yield_isr = false;
    bool expected_isr_change = false;

    //ESP_DRAM_LOGI(TAG, "dws_tamper_isr");

    if (sgh->dws_tamper_isr_change_.compare_exchange_strong(expected_isr_change, true)) {
        TimerStartFromIsr(
                sgh->dws_timer_,
                DW_SENSOR_ISR_THRESHOLD,
                &yield_isr);
    }

    if (yield_isr) {
        portYIELD_FROM_ISR();
    }
}

void
IRAM_ATTR
SuperGradhermetic::dws_timer_cb(
        void* arg)
{
    STATIC_VAR_REINIT(SuperGradhermetic*, sgh, (SuperGradhermetic*) arg);
    STATIC_VAR_REINIT(t_time, current_time_isr, timeGet());
    STATIC_VAR_REINIT(bool, in_isr, xPortInIsrContext());
    STATIC_VAR_REINIT(bool, yield_isr, false);

    if (sgh->dws_reg_read_count_ < 8) {
        if (sgh->door_window_sensor_detect_gpio_ != nullptr) {
            sgh->dws_detect_state_reg_ = (sgh->dws_detect_state_reg_ << 1) + (sgh->door_window_sensor_detect_gpio_->digital_read());
        }
        if (sgh->door_window_sensor_tamper_gpio_ != nullptr) {
            sgh->dws_tamper_state_reg_ = (sgh->dws_tamper_state_reg_ << 1) + (sgh->door_window_sensor_tamper_gpio_->digital_read());
        }

        sgh->dws_reg_read_count_++;
    }
    if (sgh->dws_reg_read_count_ == 8) {
        sgh->dws_detect_state_new_ = ((sgh->dws_detect_state_reg_&DW_SENSOR_STATUS_TRIGGERED) == DW_SENSOR_STATUS_TRIGGERED);
        sgh->dws_tamper_state_new_ = ((sgh->dws_tamper_state_reg_&DW_SENSOR_STATUS_TRIGGERED) == DW_SENSOR_STATUS_TRIGGERED);
        sgh->dws_reg_read_count_ = 0;
        sgh->dws_detect_state_reg_ = 0;
        sgh->dws_tamper_state_reg_ = 0;
        sgh->dws_detect_isr_change_ = false;
        sgh->dws_tamper_isr_change_ = false;

        if (sgh->dws_detect_state_new_ != sgh->board_state_.dws.detect_state) {
            sgh->board_state_.dws.detect_state = sgh->dws_detect_state_new_;

            sgh->dws_send_event(
                    DwsMsgType::DETECT_STATE,
                    sgh->board_state_.dws.detect_state,
                    in_isr,
                    &yield_isr);
        }

        if (sgh->dws_tamper_state_new_ != sgh->board_state_.dws.tamper_state) {
            sgh->board_state_.dws.tamper_state = sgh->dws_tamper_state_new_;

            sgh->dws_send_event(
                    DwsMsgType::TAMPER_STATE,
                    sgh->board_state_.dws.tamper_state,
                    in_isr,
                    &yield_isr);
        }
    } else {
        if (in_isr) {
            TimerStartFromIsr(
                    sgh->dws_timer_,
                    DW_SENSOR_TIMER_READ_WAIT,
                    &yield_isr);
        } else {
            TimerStart(
                    sgh->dws_timer_,
                    DW_SENSOR_TIMER_READ_WAIT);
        }
    }

    if (yield_isr) {
        portYIELD_FROM_ISR();
    }

    return;
}

void
SuperGradhermetic::dws_setup()
{
    bool dws = false;
    if (this->door_window_sensor_detect_gpio_ != nullptr) {
        this->door_window_sensor_detect_gpio_->setup();
        this->door_window_sensor_detect_gpio_->pin_mode(gpio::Flags::FLAG_INPUT | gpio::Flags::FLAG_PULLUP);
        this->door_window_sensor_detect_gpio_->attach_interrupt(
                SuperGradhermetic::dws_detect_isr,
                this,
                gpio::InterruptType::INTERRUPT_ANY_EDGE);
        dws = true;
    }
    if (this->door_window_sensor_tamper_gpio_ != nullptr) {
        this->door_window_sensor_tamper_gpio_->setup();
        this->door_window_sensor_tamper_gpio_->pin_mode(gpio::Flags::FLAG_INPUT | gpio::Flags::FLAG_PULLUP);
        this->door_window_sensor_tamper_gpio_->attach_interrupt(
                SuperGradhermetic::dws_tamper_isr,
                this,
                gpio::InterruptType::INTERRUPT_ANY_EDGE);
        dws = true;
    }

    if (dws) {
        this->dws_timer_ = TimerCreate(
                "dws_timer",
                TimerMode::XTIMER,
                false,
                SuperGradhermetic::dws_timer_cb,
                this);

        TimerStart(
                this->dws_timer_,
                DW_SENSOR_ISR_THRESHOLD);
    }
}

void
SuperGradhermetic::dws_send_event(
        DwsMsgType type,
        bool state,
        bool in_isr,
        bool* yield)
{
    static t_DwsStateMessage message;
    STATIC_VAR_REINIT(BaseType_t, xHigherPriorityTaskWoken, pdFALSE);
    if (uxQueueSpacesAvailable(this->dws_event_queue_) == 0) {
        if (in_isr) {
            xQueueReceiveFromISR(this->dws_event_queue_, &message, &xHigherPriorityTaskWoken);
            if (xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
                *yield = true;
            }
            xHigherPriorityTaskWoken = pdFALSE;
        } else {
            xQueueReceive(this->dws_event_queue_, &message, (TickType_t)0);
        }
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
        message.reset();
    }
    message.type = type;
    message.state = state;
    if (in_isr) {
        xQueueSendFromISR(this->dws_event_queue_, &message, &xHigherPriorityTaskWoken);
        if (xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
            *yield = true;
        }
    } else {
        xQueueSend(this->dws_event_queue_, &message, (TickType_t)0);
    }
    message.reset();
}

void
SuperGradhermetic::dws_handle_events()
{
    // /!\ /!\ /!\ Handler executed on MAIN loop.

    STATIC_VAR_REINIT(uint8_t, queue_receive_count, 0);

    static t_DwsStateMessage received_message;

    // Get messages from queue
    while (xQueueReceive(this->dws_event_queue_, &received_message, (TickType_t)0) == pdTRUE) {
        queue_receive_count++;
        switch (received_message.type)
        {
        case DwsMsgType::DETECT_STATE:
            {
                auto dws_detect_it = this->binary_sensors_.find("door_window_sensor");
                if (dws_detect_it != this->binary_sensors_.end()) {
                    dws_detect_it->second->publish_state(received_message.state);
                }
            }
            break;
        case DwsMsgType::TAMPER_STATE:
            {
                auto dws_tamper_it = this->binary_sensors_.find("door_window_sensor_tamper");
                if (dws_tamper_it != this->binary_sensors_.end()) {
                    dws_tamper_it->second->publish_state(received_message.state);
                }
            }
            break;
        default:
#ifdef DEBUG_DWS_READ
            ESP_LOGW(TAG, "Unknown DWS message type received: %d", get_underlying(received_message.type));
#endif
            break;
        }
        received_message.reset();
        if (queue_receive_count >= DW_SENSOR_EVENT_QUEUE_RCV_COUNT_PER_LOOP) {
#ifdef DEBUG_DWS_READ
            ESP_LOGW(TAG, "Limit DWS queue processing in loop.");
#endif
            break;
        }
    }
}


}  // namespace esphome::supergradhermetic
