#include "supergradhermetic.h"

namespace esphome::supergradhermetic {

static const char *const TAG = "supergradhermetic.buttons";


// Buttons
void
IRAM_ATTR
SuperGradhermetic::buttons_down_isr(
        SuperGradhermetic* sgh)
{
    bool yield_isr = false;
    bool expected_isr_change = false;

    if (sgh->buttons_isr_change_.compare_exchange_strong(expected_isr_change, true)) {
        TimerStartFromIsr(
                sgh->buttons_timer_,
                BTN_ISR_THRESHOLD,
                &yield_isr);
    }

    if (yield_isr) {
        portYIELD_FROM_ISR();
    }
}

void
IRAM_ATTR
SuperGradhermetic::buttons_up_isr(
        SuperGradhermetic* sgh)
{
    bool yield_isr = false;
    bool expected_isr_change = false;
    if (sgh->buttons_isr_change_.compare_exchange_strong(expected_isr_change, true)) {
        TimerStartFromIsr(
                sgh->buttons_timer_,
                BTN_ISR_THRESHOLD,
                &yield_isr);
    }

    if (yield_isr) {
        portYIELD_FROM_ISR();
    }
}

void
IRAM_ATTR
SuperGradhermetic::buttons_timer_cb(
        void* arg)
{
    STATIC_VAR_REINIT(SuperGradhermetic*, sgh, (SuperGradhermetic*) arg);
    STATIC_VAR_REINIT(t_time, current_time, timeGet());
    STATIC_VAR_REINIT(t_time, delta_temp_time, 0);
    STATIC_VAR_REINIT(bool, commit_main_button, false);
    STATIC_VAR_REINIT(bool, reset_main_button, false);
    STATIC_VAR_REINIT(bool, in_isr, xPortInIsrContext());
    STATIC_VAR_REINIT(bool, yield_isr, false);

    if (sgh->buttons_reg_read_count_ < 8) {
        if (sgh->blind_button_down_gpio_ != nullptr) {
            sgh->buttons_down_state_reg_ = (sgh->buttons_down_state_reg_ << 1) + (!sgh->blind_button_down_gpio_->digital_read());
        }
        if (sgh->blind_button_up_gpio_ != nullptr) {
            sgh->buttons_up_state_reg_ = (sgh->buttons_up_state_reg_ << 1) + (!sgh->blind_button_up_gpio_->digital_read());
        }

        sgh->buttons_reg_read_count_++;
    }
    if (sgh->buttons_reg_read_count_ == 8) {
        sgh->buttons_read_state_new_ = (((sgh->buttons_down_state_reg_&BTN_STATUS_PUSHED) == BTN_STATUS_PUSHED) * BTN_STATE_DOWN) | (((sgh->buttons_up_state_reg_&BTN_STATUS_PUSHED) == BTN_STATUS_PUSHED) * BTN_STATE_UP);
        sgh->buttons_reg_read_count_ = 0;
        sgh->buttons_down_state_reg_ = 0;
        sgh->buttons_up_state_reg_ = 0;
        sgh->buttons_isr_change_ = false;


        if (sgh->buttons_read_state_new_ != sgh->buttons_read_state_) {
            sgh->buttons_read_state_ = sgh->buttons_read_state_new_.load();

            switch (sgh->buttons_main_state_ & BTN_STATE_MASK)
            {
            case BTN_STATE_NONE:
                switch (sgh->buttons_read_state_)
                {
                case BTN_STATE_DOWN:
                case BTN_STATE_UP:
                case BTN_STATE_STOP:
                    sgh->buttons_main_state_ = sgh->buttons_read_state_.load();
                    sgh->buttons_main_state_time_start_ = current_time;
                    break;
                case BTN_STATE_NONE:
                default:
                    break;
                }
                break;
            case BTN_STATE_DOWN:
                switch (sgh->buttons_read_state_)
                {
                case BTN_STATE_STOP:
                    sgh->buttons_main_state_ = sgh->buttons_read_state_.load();
                    sgh->buttons_main_state_time_start_ = current_time;
                    sgh->buttons_main_state_time_stop_ = 0;
                    break;
                case BTN_STATE_NONE:
                case BTN_STATE_UP:
                    if (sgh->buttons_main_state_time_stop_ == 0) {
                        sgh->buttons_main_state_time_stop_ = current_time;
                    }
                    commit_main_button = true;
                    reset_main_button = true;
                    break;
                case BTN_STATE_DOWN:
                default:
                    break;
                }
                break;
            case BTN_STATE_UP:
                switch (sgh->buttons_read_state_)
                {
                case BTN_STATE_STOP:
                    sgh->buttons_main_state_ = sgh->buttons_read_state_.load();
                    sgh->buttons_main_state_time_start_ = current_time;
                    sgh->buttons_main_state_time_stop_ = 0;
                    break;
                case BTN_STATE_NONE:
                case BTN_STATE_DOWN:
                    if (sgh->buttons_main_state_time_stop_ == 0) {
                        sgh->buttons_main_state_time_stop_ = current_time;
                    }
                    commit_main_button = true;
                    reset_main_button = true;
                    break;
                case BTN_STATE_UP:
                default:
                    break;
                }
                break;
            case BTN_STATE_STOP:
                switch (sgh->buttons_read_state_)
                {
                case BTN_STATE_NONE:
                case BTN_STATE_DOWN:
                case BTN_STATE_UP:
                    if (sgh->buttons_main_state_time_stop_ == 0) {
                        sgh->buttons_main_state_time_stop_ = current_time;
                    }
                    commit_main_button = true;
                    reset_main_button = true;
                    break;
                case BTN_STATE_STOP:
                default:
                    break;
                }
                break;
            default:
                break;
            }
        }

        if (sgh->buttons_main_state_ != BTN_STATE_NONE) {
            delta_temp_time = timeDiff(
                    sgh->buttons_main_state_time_start_,
                    current_time);

            if (delta_temp_time > BTN_AUTORESET) {
                reset_main_button = true;
            }

            if (sgh->buttons_main_state_time_stop_ != 0) {
                delta_temp_time = timeDiff(
                        sgh->buttons_main_state_time_start_,
                        sgh->buttons_main_state_time_stop_);
            }

            if (delta_temp_time > BTN_LONG_PRESS_THRESHOLD &&
                !(sgh->buttons_main_state_ & BTN_STATE_LONGPRESS))
            {
                sgh->buttons_main_state_ |= BTN_STATE_LONGPRESS;
                commit_main_button = true;
            }

            if (delta_temp_time > BTN_VERY_LONG_PRESS_THRESHOLD &&
                !(sgh->buttons_main_state_ & BTN_STATE_VERY_LONGPRESS))
            {
                sgh->buttons_main_state_ |= BTN_STATE_VERY_LONGPRESS;
                sgh->buttons_main_state_ &= ~(BTN_STATE_PROCESSED);
                commit_main_button = true;
            }

            commit_main_button = commit_main_button && !(sgh->buttons_main_state_ & BTN_STATE_PROCESSED);

            if (commit_main_button) {
                sgh->buttons_send_event(
                        BtnMsgType::BUTTON_STATE,
                        sgh->buttons_main_state_,
                        in_isr,
                        &yield_isr);
                sgh->buttons_main_state_ |= BTN_STATE_PROCESSED;
            }

            if (reset_main_button) {
                sgh->buttons_main_state_ = BTN_STATE_NONE;
                sgh->buttons_main_state_time_start_ = 0;
                sgh->buttons_main_state_time_stop_ = 0;
            } else {
                if (in_isr) {
                    TimerStartFromIsr(
                            sgh->buttons_timer_,
                            BTN_ISR_THRESHOLD,
                            &yield_isr);
                } else {
                    TimerStart(
                            sgh->buttons_timer_,
                            BTN_ISR_THRESHOLD);
                }
            }
        }
    } else {
        if (in_isr) {
            TimerStartFromIsr(
                    sgh->buttons_timer_,
                    BTN_TIMER_READ_WAIT,
                    &yield_isr);
        } else {
            TimerStart(
                    sgh->buttons_timer_,
                    BTN_TIMER_READ_WAIT);
        }
    }

    if (yield_isr) {
        portYIELD_FROM_ISR();
    }

    return;
}

void
SuperGradhermetic::buttons_setup()
{
    bool buttons = false;
    if (this->blind_button_up_gpio_ != nullptr) {
        this->blind_button_up_gpio_->setup();
        this->blind_button_up_gpio_->pin_mode(gpio::Flags::FLAG_INPUT | gpio::Flags::FLAG_PULLUP);
        this->blind_button_up_gpio_->attach_interrupt(
                SuperGradhermetic::buttons_up_isr,
                this,
                gpio::InterruptType::INTERRUPT_ANY_EDGE);
        buttons = true;
    }

    if (this->blind_button_down_gpio_ != nullptr) {
        this->blind_button_down_gpio_->setup();
        this->blind_button_down_gpio_->pin_mode(gpio::Flags::FLAG_INPUT | gpio::Flags::FLAG_PULLUP);
        this->blind_button_down_gpio_->attach_interrupt(
                SuperGradhermetic::buttons_down_isr,
                this,
                gpio::InterruptType::INTERRUPT_ANY_EDGE);
        buttons = true;
    }

    if (buttons) {
        this->buttons_timer_ = TimerCreate(
                "buttons_timer",
                TimerMode::XTIMER,
                false,
                SuperGradhermetic::buttons_timer_cb,
                this);

        TimerStart(
                this->buttons_timer_,
                BTN_ISR_THRESHOLD);
    }
}


void
SuperGradhermetic::buttons_send_event(
        BtnMsgType type,
        uint8_t state,
        bool in_isr,
        bool* yield)
{
    static t_BtnStateMessage message;
    STATIC_VAR_REINIT(BaseType_t, xHigherPriorityTaskWoken, pdFALSE);
    if (uxQueueSpacesAvailable(this->buttons_event_queue_) == 0) {
        if (in_isr) {
            xQueueReceiveFromISR(this->buttons_event_queue_, &message, &xHigherPriorityTaskWoken);
            if (xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
                *yield = true;
            }
            xHigherPriorityTaskWoken = pdFALSE;
        } else {
            xQueueReceive(this->buttons_event_queue_, &message, (TickType_t)0);
        }
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
        message.reset();
    }
    message.type = type;
    message.state = state;
    if (in_isr) {
        xQueueSendFromISR(this->buttons_event_queue_, &message, &xHigherPriorityTaskWoken);
        if (xHigherPriorityTaskWoken != pdFALSE && yield != nullptr) {
            *yield = true;
        }
    } else {
        xQueueSend(this->buttons_event_queue_, &message, (TickType_t)0);
    }
    message.reset();
}

void
SuperGradhermetic::buttons_handle_events()
{
    STATIC_VAR_REINIT(uint8_t, button_process_state, BTN_STATE_NONE);
    STATIC_VAR_REINIT(uint32_t, vro_cmd, VRO_CMD_NONE);
    STATIC_VAR_REINIT(uint32_t, vro_cmd_val, VRO_CMD_VAL_NONE);
    STATIC_VAR_REINIT(uint8_t, vro_state_mode, VRO_STATE_MODE_GET(this->board_state_.vro.mode));

    static t_BtnStateMessage received_message;

    // Get messages from queue
    if (xQueueReceive(this->buttons_event_queue_, &received_message, (TickType_t)0) == pdTRUE) {
        switch (received_message.type)
        {
        case BtnMsgType::BUTTON_STATE:
            {
                button_process_state = received_message.state;

#ifdef DEBUG_BTN_READ
                if (button_process_state != BTN_STATE_NONE) {
                    ESP_LOGD(TAG, "buttons_read: %s %s %s%s%s",
                            (button_process_state & BTN_STATE_STOP) == BTN_STATE_DOWN ? "DOWN" : "",
                            (button_process_state & BTN_STATE_STOP) == BTN_STATE_UP ? "UP" : "",
                            (button_process_state & BTN_STATE_STOP) == BTN_STATE_STOP ? "STOP" : "",
                            (button_process_state & BTN_STATE_LONGPRESS) == BTN_STATE_LONGPRESS ? " LONGPRESS" : "",
                            (button_process_state & BTN_STATE_VERY_LONGPRESS) == BTN_STATE_VERY_LONGPRESS ? " VERY_LONGPRESS" : "");
                }
#endif
            }
            break;
        default:
#ifdef DEBUG_BTN_READ
            ESP_LOGW(TAG, "Unknown Buttons message type received: %d", get_underlying(received_message.type));
#endif
            break;
        }
        received_message.reset();
    }


    if (button_process_state == BTN_STATE_NONE) {
        goto out;
    }

    if (button_process_state & BTN_STATE_VERY_LONGPRESS) {
        vro_cmd = VRO_CMD_RESET;
    } else {
        switch (button_process_state & BTN_STATE_MASK)
        {
        case BTN_STATE_DOWN:
            switch (vro_state_mode)
            {
            case VRO_STATE_MODE_SLAT:
            case VRO_STATE_MODE_BLIND_TO_SLAT:
                if (button_process_state & BTN_STATE_LONGPRESS) {
                    vro_cmd = VRO_CMD_CLOSE;
                } else {
                    // if (this->vro_cmd_cmd_ == VRO_CMD_NONE) {
                    //     this->vro_cmd_cmd_ = VRO_CMD_SLAT_CLOSE;
                    // }
                    vro_cmd = VRO_CMD_SLAT_CLOSE;
                }
                break;

            case VRO_STATE_MODE_BLIND:
            case VRO_STATE_MODE_SLAT_TO_BLIND:
            default:
                vro_cmd = VRO_CMD_CLOSE;
                break;
            }
            break;

        case BTN_STATE_UP:
            switch (vro_state_mode)
            {
            case VRO_STATE_MODE_SLAT:
            case VRO_STATE_MODE_BLIND_TO_SLAT:
                if (button_process_state & BTN_STATE_LONGPRESS) {
                    vro_cmd = VRO_CMD_OPEN;
                } else {
                    // if (this->vro_cmd_cmd_ == VRO_CMD_NONE) {
                    //     this->vro_cmd_cmd_ = VRO_CMD_SLAT_OPEN;
                    // }
                    vro_cmd = VRO_CMD_SLAT_OPEN;
                }
                break;

            case VRO_STATE_MODE_BLIND:
            case VRO_STATE_MODE_SLAT_TO_BLIND:
            default:
                vro_cmd = VRO_CMD_OPEN;
                break;
            }
            break;

        case BTN_STATE_STOP:
            switch (vro_state_mode)
            {
            case VRO_STATE_MODE_SLAT:
            case VRO_STATE_MODE_BLIND_TO_SLAT:
                break;

            case VRO_STATE_MODE_BLIND:
            case VRO_STATE_MODE_SLAT_TO_BLIND:
            default:
                if (button_process_state & BTN_STATE_LONGPRESS) {
                    vro_cmd = VRO_CMD_SLAT_VAL;
                    // Ensure the value is within valid bounds [VRO_STATE_POSITION_CLOSE, VRO_STATE_POSITION_OPEN]
                    vro_cmd_val = clamp(board_state_.config.default_slat_orientation, (uint32_t)(VRO_STATE_POSITION_CLOSE), (uint32_t)(VRO_STATE_POSITION_OPEN));
                } else {
                    vro_cmd = VRO_CMD_STOP;
                }
                break;
            }
            break;

        case BTN_STATE_NONE:
        default:
            break;
        }
    }

    if (vro_cmd != VRO_CMD_NONE) {
#ifdef DEBUG_BTN_CMD
        ESP_LOGD(TAG, "vro_send_command(%ld|%ld)", vro_cmd, vro_cmd_val);
#endif
        vro_send_command(
                vro_cmd,
                vro_cmd_val);
    }

out:
    return;
}


}  // namespace esphome::supergradhermetic
