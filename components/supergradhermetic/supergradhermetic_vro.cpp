#include "soc/gpio_reg.h"

#include "supergradhermetic.h"
#include "cover/supergradhermetic_cover.h"

namespace esphome::supergradhermetic {

static const char *const TAG = "supergradhermetic.vro";


void
IRAM_ATTR
SuperGradhermetic::vro_isg_relay_command(
        bool enable,
        uint32_t command)
{
    if (this->isg_relay_a_gpio_ != nullptr && (command & this->vro_cmd_process_port_cmd_a_mask_)) {
        this->isg_relay_a_gpio_->digital_write(enable);
    }
    if (this->isg_relay_b_gpio_ != nullptr && (command & this->vro_cmd_process_port_cmd_b_mask_)) {
        this->isg_relay_b_gpio_->digital_write(enable);
    }
}

void
IRAM_ATTR
SuperGradhermetic::vro_relay_timer_cb(
        void* arg)
{
    STATIC_VAR_REINIT(SuperGradhermetic*, sgh, (SuperGradhermetic*) arg);
    STATIC_VAR_REINIT(bool, in_isr, xPortInIsrContext());
    STATIC_VAR_REINIT(time_t, timer_delay, 0);
    STATIC_VAR_REINIT(bool, yield_isr, false);
    static t_time current_time_isr = 0;

    switch (sgh->vro_cmd_process_state_) {
        case VRO_CMD_PROCESS_STATE_START:
            if ((sgh->vro_cmd_process_port_cmd_ & sgh->vro_cmd_process_port_cmd_a_mask_)) {
                sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_RELAY_A;
                timer_delay = VRO_CMD_TIMER_DELAY_MS;
            } else if ((sgh->vro_cmd_process_port_cmd_ & sgh->vro_cmd_process_port_cmd_b_mask_)) {
                sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_RELAY_B;
                timer_delay = VRO_CMD_TIMER_DELAY_MS;
            } else {
                sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_ENDING;
                timer_delay = VRO_CMD_TIMER_DELAY_MS;
            }
            break;
        case VRO_CMD_PROCESS_STATE_RELAY_A:
#ifndef DEBUG_VRO_DISABLE_RELAYS
            sgh->vro_isg_relay_command(
                    true,
                    sgh->vro_cmd_process_port_cmd_a_mask_);
#endif
            if ((sgh->vro_cmd_process_port_cmd_ & sgh->vro_cmd_process_port_cmd_b_mask_)) {
                sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_RELAY_B;
                timer_delay = VRO_CMD_TIMER_RELAY_DELAY_MS;
            } else {
                sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_WAIT;
                timer_delay = sgh->vro_cmd_process_duration;
            }
            break;
        case VRO_CMD_PROCESS_STATE_RELAY_B:
#ifndef DEBUG_VRO_DISABLE_RELAYS
            sgh->vro_isg_relay_command(
                    true,
                    sgh->vro_cmd_process_port_cmd_b_mask_);
#endif
            sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_WAIT;
            timer_delay = sgh->vro_cmd_process_duration;
            break;
        case VRO_CMD_PROCESS_STATE_WAIT:
#ifndef DEBUG_VRO_DISABLE_RELAYS
            sgh->vro_isg_relay_command(
                    false,
                    sgh->vro_cmd_process_port_cmd_);
#endif
            sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_ENDING;
            current_time_isr = timeGet();
            sgh->vro_operation_begin_time_ = current_time_isr;
            sgh->vro_operation_position_time_ = current_time_isr;
            timer_delay = VRO_CMD_TIMER_END_DELAY_MS;
            break;
        case VRO_CMD_PROCESS_STATE_ENDING:
            sgh->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_END;
            break;
        case VRO_CMD_PROCESS_STATE_END:
            break;
        default:
            break;
    }

    if (timer_delay > 0) {
        if (in_isr) {
            TimerStartFromIsr(
                    sgh->vro_relay_timer_,
                    timer_delay,
                    &yield_isr);
        } else {
            TimerStart(
                    sgh->vro_relay_timer_,
                    timer_delay);
        }
    }

    if (yield_isr) {
        portYIELD_FROM_ISR();
    }
}


void
SuperGradhermetic::vro_setup()
{
    if (this->isg_relay_a_gpio_ != nullptr) {
        this->isg_relay_a_gpio_->setup();
        this->isg_relay_a_gpio_->digital_write(false);
        this->isg_relay_a_gpio_->pin_mode(gpio::Flags::FLAG_OUTPUT);
#ifdef USE_ESP32
        this->isg_relay_a_gpio_->set_drive_strength(gpio_drive_cap_t::GPIO_DRIVE_CAP_3);
#endif
        this->vro_cmd_process_port_cmd_a_mask_ = VRO_CMD_PROCESS_PORT_CMD_A_MASK;
    }
    if (this->isg_relay_b_gpio_ != nullptr) {
        this->isg_relay_b_gpio_->setup();
        this->isg_relay_b_gpio_->digital_write(false);
        this->isg_relay_b_gpio_->pin_mode(gpio::Flags::FLAG_OUTPUT);
#ifdef USE_ESP32
        this->isg_relay_b_gpio_->set_drive_strength(gpio_drive_cap_t::GPIO_DRIVE_CAP_3);
#endif
        this->vro_cmd_process_port_cmd_b_mask_ = VRO_CMD_PROCESS_PORT_CMD_B_MASK;
    }

    this->vro_relay_timer_ = TimerCreate(
            "vro_relay_timer",
#ifdef USE_ESP32
            TimerMode::ESP_TIMER,
#else
            TimerMode::XTIMER,
#endif
            false,
            SuperGradhermetic::vro_relay_timer_cb,
            this);
}


void
SuperGradhermetic::vro_handle_commands()
{
    // /!\ /!\ /!\ Handler executed on VRO Task loop.

    static t_VroCommandMessage received_message;
    static uint32_t vro_cmd = VRO_CMD_NONE;
    static uint32_t vro_cmd_val = VRO_CMD_VAL_NONE;

    STATIC_VAR_REINIT(bool, reset_cmd, false);
    STATIC_VAR_REINIT(bool, vro_is_slat, VRO_STATE_MODE_IS_SLAT(this->board_state_.vro.mode));
    STATIC_VAR_REINIT(bool, vro_is_blind_to_slat, VRO_STATE_MODE_IS_BLIND_TO_SLAT(this->board_state_.vro.mode));
    STATIC_VAR_REINIT(int32_t, vro_position, this->board_state_.vro.position);

#ifdef DEBUG_VRO_CMD
    STATIC_VAR_REINIT(bool, update_debug_cmd, false);
#endif

    if (this->vro_cmd_process_) {
        if (this->vro_cmd_process_state_ == VRO_CMD_PROCESS_STATE_END) {
            this->vro_cmd_process_ = false;

            if (this->vro_cmd_process_update_state_sync_) {
                vro_send_save_state_event(
                        VRO_STATE_MODE_GET(this->board_state_.vro.mode),
                        this->board_state_.vro.operation,
                        this->board_state_.vro.position,
                        this->board_state_.vro.motor_position,
                        this->board_state_.vro.target_position,
                        true);
            }

            this->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_IDLE;
            this->vro_cmd_process_duration = 0;
            this->vro_cmd_process_port_cmd_ = 0;
            this->vro_cmd_process_update_state_sync_ = false;
            goto update_status;
        } else {
            goto out;
        }
    }

    // Get messages from queue
    if (xQueueReceive(this->vro_cmd_queue_, &received_message, (TickType_t)0) == pdTRUE) {
        switch (received_message.type)
        {
        case VroCommandMsgType::COMMAND:
            vro_cmd = received_message.cmd;
            vro_cmd_val = received_message.val;
            // Validate value from queue to prevent corruption
            if (vro_cmd_val != VRO_CMD_VAL_NONE && vro_cmd_val > VRO_STATE_POSITION_OPEN) {
                vro_cmd_val = clamp(vro_cmd_val, (uint32_t)VRO_STATE_POSITION_CLOSE, (uint32_t)VRO_STATE_POSITION_OPEN);
            }
#ifdef DEBUG_VRO_CMD
            ESP_LOGD(TAG, "Received VRO Command: Cmd:%ld, Val:%ld, Pos:%ld, IsSlat:%d, IsBlindToSlat:%d, Ready:%d, VroCmdProcess:%d, BeginTime:%lu",
                    vro_cmd,
                    vro_cmd_val,
                    vro_position,
                    vro_is_slat,
                    vro_is_blind_to_slat,
                    this->vro_ready_.load(),
                    this->vro_cmd_process_.load(),
                    this->vro_operation_begin_time_.load());
#endif
            break;

        default:
            break;
        }
        received_message.reset();
    }

    switch (vro_cmd)
    {
    case VRO_CMD_STATUS:
        vro_process_command(vro_cmd);
        reset_cmd = true;
#ifdef DEBUG_VRO_CMD
        update_debug_cmd = true;
#endif
        break;

    case VRO_CMD_CLOSE:
    case VRO_CMD_OPEN:
    case VRO_CMD_STOP:
    case VRO_CMD_SLAT:
    case VRO_CMD_SLAT_CLOSE:
    case VRO_CMD_SLAT_OPEN:
        if (this->vro_ready_) {
            vro_process_command(vro_cmd);
            reset_cmd = true;
#ifdef DEBUG_VRO_CMD
            update_debug_cmd = true;
#endif
        }
        break;

    case VRO_CMD_BLIND_VAL:
        if (this->vro_ready_) {
            if (vro_is_slat) {
                if (vro_cmd_val <= this->blind_to_slat_high_position_) {
                    vro_cmd = VRO_CMD_CLOSE;
                } else {
                    vro_cmd = VRO_CMD_OPEN;
                }
            } else {
                if (vro_cmd_val < this->board_state_.vro.position) {
                    vro_cmd = VRO_CMD_CLOSE;
                } else if (vro_cmd_val > this->board_state_.vro.position) {
                    vro_cmd = VRO_CMD_OPEN;
                } else {
                    vro_cmd = VRO_CMD_NONE;
                    vro_cmd_val = VRO_CMD_VAL_NONE;
                }
            }
            vro_process_command(
                    vro_cmd,
                    vro_cmd_val);
            reset_cmd = true;
#ifdef DEBUG_VRO_CMD
            update_debug_cmd = true;
#endif
        }
        break;

    case VRO_CMD_SLAT_VAL:
        if (this->vro_ready_) {
            if (!vro_is_slat) {
                if (vro_is_blind_to_slat) {
                    if (vro_cmd_val != VRO_CMD_VAL_NONE) {
#ifdef DEBUG_VRO_CMD
                    ESP_LOGD(TAG, "VRO_CMD_SLAT_VAL: Update target position to %ld (Cmd:%ld, Val:%ld)",
                            vro_cmd_val,
                            vro_cmd,
                            vro_cmd_val);
#endif
                        this->board_state_.vro.target_position = vro_cmd_val;
                    }
                } else {
                    vro_process_command(
                            VRO_CMD_SLAT,
                            vro_cmd_val);
                }
            } else {
                // Slat mode: process the command to reach the target position
                if (vro_cmd_val != VRO_CMD_VAL_NONE) {
                    if (vro_position < vro_cmd_val) {
                        vro_process_command(
                                VRO_CMD_SLAT_OPEN,
                                vro_cmd_val);
                    } else if (vro_position > vro_cmd_val) {
                        vro_process_command(
                                VRO_CMD_SLAT_CLOSE,
                                vro_cmd_val);
                    }
                }
            }
            reset_cmd = true;
#ifdef DEBUG_VRO_CMD
            update_debug_cmd = true;
#endif
        }
        break;

    case VRO_CMD_RESET:
        vro_process_command(vro_cmd);
        reset_cmd = true;
#ifdef DEBUG_VRO_CMD
        update_debug_cmd = true;
#endif
        break;

    case VRO_CMD_NONE:
    default:
        break;
    }


#ifdef DEBUG_VRO_CMD
    if (update_debug_cmd) {
        ESP_LOGD(TAG, "VRO Command: Cmd:%ld, Val:%ld, Pos:%ld, IsSlat:%d, IsBlindToSlat:%d, Ready:%d, VroCmdProcess:%d, BeginTime:%lu, Reset:%d",
                vro_cmd,
                vro_cmd_val,
                vro_position,
                vro_is_slat,
                vro_is_blind_to_slat,
                this->vro_ready_.load(),
                this->vro_cmd_process_.load(),
                this->vro_operation_begin_time_.load(),
                reset_cmd);
    }
#endif

    if (reset_cmd) {
        vro_cmd = VRO_CMD_NONE;
        vro_cmd_val = VRO_CMD_VAL_NONE;
    }

update_status:
    vro_update_status();

out:
    return;
}

void
SuperGradhermetic::vro_process_command(
        uint32_t cmd,
        uint32_t val)
{
#ifdef DEBUG_VRO_CMD
    ESP_LOGD(TAG, "vro_process_command(Cmd:%ld, Val:%ld)",
            cmd,
            val);
#endif

    // Validate input value before processing - prevent out-of-bounds corruption
    if (val != VRO_CMD_VAL_NONE) {
        val = clamp(val, (uint32_t)VRO_STATE_POSITION_CLOSE, (uint32_t)VRO_STATE_POSITION_OPEN);
    }

    STATIC_VAR_REINIT(uint32_t, vro_port_cmd, 0);
    STATIC_VAR_REINIT(t_time, vro_port_cmd_duration, 0);
    STATIC_VAR_REINIT(bool, vro_is_slat, VRO_STATE_MODE_IS_SLAT(this->board_state_.vro.mode));
    STATIC_VAR_REINIT(bool, vro_is_blind_to_slat, VRO_STATE_MODE_IS_BLIND_TO_SLAT(this->board_state_.vro.mode));
    STATIC_VAR_REINIT(int32_t, vro_position, this->board_state_.vro.position);
    STATIC_VAR_REINIT(bool, cmd_handled, false);
    STATIC_VAR_REINIT(bool, notify_state, false);
    STATIC_VAR_REINIT(bool, update_state_sync, false);


    switch (cmd)
    {
    case VRO_CMD_STATUS:
        notify_state = true;
        break;

    case VRO_CMD_RESET:
        cmd_handled = true;
        update_state_sync = true;
        vro_port_cmd = this->vro_cmd_process_port_cmd_b_mask_;
        vro_port_cmd_duration = VRO_CMD_RESET_DURATION;
        this->board_state_.vro.mode = VRO_STATE_MODE_RESET;
        this->board_state_.vro.operation = VRO_STATE_OPERATION_IDLE;
        this->board_state_.vro.position = VRO_STATE_POSITION_OPEN;
        this->board_state_.vro.motor_position = VRO_STATE_POSITION_OPEN;
        this->board_state_.vro.target_position = VRO_STATE_POSITION_INVALID;
        this->cover_previous_operation_ = cover::COVER_OPERATION_IDLE;
        this->cover_previous_position_ = -1.0f;
        this->cover_previous_tilt_ = -1.0f;
        this->previous_mode_ = VRO_STATE_MODE_NONE;
        this->previous_operation_ = VRO_STATE_OPERATION_INVALID;
        this->previous_position_ = VRO_STATE_POSITION_INVALID;
        this->previous_motor_position_ = VRO_STATE_POSITION_INVALID;
        this->previous_target_position_ = VRO_STATE_POSITION_INVALID;
        break;

    case VRO_CMD_CLOSE:
        cmd_handled = true;
        update_state_sync = true;
        vro_port_cmd = this->vro_cmd_process_port_cmd_a_mask_;
        if (vro_is_slat) {
            vro_port_cmd_duration = VRO_CMD_SLAT_TO_BLIND_CLOSE_DURATION;
            this->board_state_.vro.mode = VRO_STATE_MODE_SLAT_TO_BLIND;
            this->board_state_.vro.operation = VRO_STATE_OPERATION_SLAT_EXIT|VRO_STATE_OPERATION_CLOSE;
        } else {
            vro_port_cmd_duration = VRO_CMD_BLIND_CLOSE_DURATION;
            if (vro_is_blind_to_slat) {
                this->board_state_.vro.mode = VRO_STATE_MODE_SLAT_TO_BLIND;
                this->board_state_.vro.operation = VRO_STATE_OPERATION_SLAT_EXIT|VRO_STATE_OPERATION_CLOSE;
            } else {
                this->board_state_.vro.mode = VRO_STATE_MODE_BLIND;
                this->board_state_.vro.operation = VRO_STATE_OPERATION_CLOSE;
            }
        }
        this->board_state_.vro.target_position = (val != VRO_CMD_VAL_NONE)
                ? val
                : VRO_STATE_POSITION_INVALID;
        break;

    case VRO_CMD_OPEN:
        cmd_handled = true;
        update_state_sync = true;
        vro_port_cmd = this->vro_cmd_process_port_cmd_b_mask_;
        if (vro_is_slat) {
            vro_port_cmd_duration = VRO_CMD_SLAT_TO_BLIND_OPEN_DURATION;
            this->board_state_.vro.mode = VRO_STATE_MODE_SLAT_TO_BLIND;
            this->board_state_.vro.operation = VRO_STATE_OPERATION_SLAT_EXIT|VRO_STATE_OPERATION_OPEN;
        } else {
            vro_port_cmd_duration = VRO_CMD_BLIND_OPEN_DURATION;
            if (vro_is_blind_to_slat) {
                this->board_state_.vro.mode = VRO_STATE_MODE_SLAT_TO_BLIND;
                this->board_state_.vro.operation = VRO_STATE_OPERATION_SLAT_EXIT|VRO_STATE_OPERATION_OPEN;
            } else {
                this->board_state_.vro.mode = VRO_STATE_MODE_BLIND;
                this->board_state_.vro.operation = VRO_STATE_OPERATION_OPEN;
            }
        }
        this->board_state_.vro.target_position = (val != VRO_CMD_VAL_NONE)
                ? val
                : VRO_STATE_POSITION_INVALID;
        break;

    case VRO_CMD_STOP:
        if (!vro_is_slat) {
            cmd_handled = true;
            update_state_sync = true;
            vro_port_cmd = this->vro_cmd_process_port_cmd_a_mask_ | this->vro_cmd_process_port_cmd_b_mask_;
            vro_port_cmd_duration = VRO_CMD_BLIND_STOP_DURATION;
            this->board_state_.vro.operation |= VRO_STATE_OPERATION_STOP;

            notify_state = true;
        }
        break;

    case VRO_CMD_SLAT:
        if (!vro_is_slat) {
            cmd_handled = true;
            update_state_sync = true;
            vro_port_cmd = this->vro_cmd_process_port_cmd_a_mask_ | this->vro_cmd_process_port_cmd_b_mask_;
            vro_port_cmd_duration = VRO_CMD_BLIND_TO_SLAT_DURATION;
            this->board_state_.vro.mode = VRO_STATE_MODE_BLIND_TO_SLAT;
            this->board_state_.vro.operation = VRO_STATE_OPERATION_SLAT_INIT;
            this->board_state_.vro.target_position = (val != VRO_CMD_VAL_NONE)
                    ? val
                    : VRO_STATE_POSITION_INVALID;
        }
        break;

    case VRO_CMD_SLAT_CLOSE:
        if (vro_is_slat &&
            vro_position > (int32_t)VRO_STATE_POSITION_CLOSE)
        {
            cmd_handled = true;
            update_state_sync = true;
            vro_port_cmd = this->vro_cmd_process_port_cmd_a_mask_;
            vro_port_cmd_duration = VRO_CMD_SLAT_ANGLE_CLOSE_DURATION;

            this->board_state_.vro.operation = VRO_STATE_OPERATION_CLOSE;
            this->board_state_.vro.target_position = (val != VRO_CMD_VAL_NONE)
                    ? val
                    : VRO_STATE_POSITION_INVALID;
        }
        break;

    case VRO_CMD_SLAT_OPEN:
        if (vro_is_slat &&
            vro_position < (int32_t)VRO_STATE_POSITION_OPEN)
        {
            cmd_handled = true;
            update_state_sync = true;
            vro_port_cmd = this->vro_cmd_process_port_cmd_b_mask_;
            vro_port_cmd_duration = VRO_CMD_SLAT_ANGLE_OPEN_DURATION;

            this->board_state_.vro.operation = VRO_STATE_OPERATION_OPEN;
            this->board_state_.vro.target_position = (val != VRO_CMD_VAL_NONE)
                    ? val
                    : VRO_STATE_POSITION_INVALID;
        }
        break;

    default:
        break;
    }

#ifdef DEBUG_VRO_CMD
    ESP_LOGD(TAG, "VRO_Cmd(Cmd:%ld, Mode:%02x, Op:%02x, %s, Pos:%ld, %s)",
            cmd,
            this->board_state_.vro.mode,
            this->board_state_.vro.operation,
            vro_is_slat ? "SLAT" : "BLIND",
            vro_position,
            cmd_handled ? "HANDLED" : "Not HANDLED");
#endif

    if (cmd_handled) {
        if (vro_port_cmd) {
            this->vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_START;
            this->vro_cmd_process_duration = vro_port_cmd_duration;
            this->vro_cmd_process_port_cmd_ = vro_port_cmd;
            this->vro_cmd_process_update_state_sync_ = update_state_sync;

            this->vro_cmd_process_ = true;

            TimerStart(
                    this->vro_relay_timer_,
                    VRO_CMD_TIMER_START_DELAY_MS);

            update_state_sync = false;
        }
        notify_state = true;
    }

    if (notify_state) {
        vro_notify_state(false);
    }

    if (update_state_sync) {
        vro_send_save_state_event(
                VRO_STATE_MODE_GET(this->board_state_.vro.mode),
                this->board_state_.vro.operation,
                this->board_state_.vro.position,
                this->board_state_.vro.motor_position,
                this->board_state_.vro.target_position,
                true);
    }
}

void
SuperGradhermetic::vro_update_status()
{
    STATIC_VAR_REINIT(t_time, delta_temp_time, 0);
    STATIC_VAR_REINIT(int32_t, vro_position, this->board_state_.vro.position);
    STATIC_VAR_REINIT(bool, reset_timer, false);
    STATIC_VAR_REINIT(bool, notify_state, false);
    STATIC_VAR_REINIT(bool, notify_state_forced, false);
    STATIC_VAR_REINIT(bool, update_state, false);
    STATIC_VAR_REINIT(bool, update_state_sync, false);
    STATIC_VAR_REINIT(bool, ready, true);
    STATIC_VAR_REINIT(bool, end, false);
    STATIC_VAR_REINIT(bool, timeout, false);
    static t_time current_time = 0;

#ifdef DEBUG_VRO_STATUS
    STATIC_VAR_REINIT(bool, update_debug_status, false);
#endif

    // ready when relay timer finished processing (vro_cmd_process_ cleared to false by command handler)
    ready = (this->vro_cmd_process_ == false);

    if (!ready) {
        this->vro_ready_ = ready;

#ifdef DEBUG_VRO_STATUS
        ESP_LOGD(TAG, "vro_update_status(Ready:%d)", ready);
#endif
        goto out;
    }

    current_time = timeGet();
    delta_temp_time = timeDiff(
            this->vro_push_state_time_,
            current_time);
    if (delta_temp_time >= VRO_STATE_PUSH_INTERVAL) {
        notify_state = true;
        notify_state_forced = true;
    }

    switch (this->board_state_.vro.mode)
    {
    case VRO_STATE_MODE_BLIND:
        switch (this->board_state_.vro.operation)
        {
        case VRO_STATE_OPERATION_WAIT:
        case VRO_STATE_OPERATION_WAIT|VRO_STATE_OPERATION_CLOSE:
        case VRO_STATE_OPERATION_WAIT|VRO_STATE_OPERATION_OPEN:
            delta_temp_time = timeDiff(
                    this->vro_operation_position_time_,
                    current_time);
            if (delta_temp_time >= (this->vro_operation_wait_duration_)) {
                this->board_state_.vro.operation &=~(VRO_STATE_OPERATION_WAIT);
                update_state_sync = true;
                if (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE) {
                    end = true;
                } else {
                    this->vro_operation_begin_time_ = current_time;
                    this->vro_operation_position_time_ = this->vro_operation_begin_time_.load();
                }
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_CLOSE:
        case VRO_STATE_OPERATION_OPEN:
            {
                int32_t vro_operation_time = this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE
                        ? -(this->close_duration_)
                        : this->open_duration_;
                int vro_position_end = ((this->board_state_.vro.target_position != VRO_STATE_POSITION_INVALID)
                        ? this->board_state_.vro.target_position
                        : (this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE)
                                ? VRO_STATE_POSITION_CLOSE
                                : VRO_STATE_POSITION_OPEN);

                delta_temp_time = timeDiff(
                        this->vro_operation_begin_time_,
                        current_time);
                if (delta_temp_time >= (abs(vro_operation_time) + VRO_CMD_TIMEOUT)){
                    timeout = true;
                    end = true;
                } else {
                    vro_update_positions(
                            current_time,
                            &vro_position,
                            &this->board_state_.vro.motor_position,
                            vro_operation_time);
                    update_state = true;
                    this->board_state_.vro.position = vro_position;
                    if (this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE) {
                        if (vro_position <= vro_position_end) {
                            if (this->board_state_.vro.target_position != VRO_STATE_POSITION_INVALID) {
                                vro_process_command(VRO_CMD_STOP);
                            } else {
                                update_state_sync = true;
                            }
                            this->board_state_.vro.operation = VRO_STATE_OPERATION_WAIT;
                            this->vro_operation_position_time_ = current_time;
                            this->vro_operation_wait_duration_ = this->motor_security_duration_;
                        }
                    } else {
                        if (vro_position >= vro_position_end) {
                            if (this->board_state_.vro.target_position != VRO_STATE_POSITION_INVALID) {
                                vro_process_command(VRO_CMD_STOP);
                            } else {
                                update_state_sync = true;
                            }
                            this->board_state_.vro.operation = VRO_STATE_OPERATION_WAIT;
                            this->vro_operation_position_time_ = current_time;
                            this->vro_operation_wait_duration_ = this->motor_security_duration_;
                        }
                    }

                    notify_state = true;
                }
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_STOP|VRO_STATE_OPERATION_CLOSE:
        case VRO_STATE_OPERATION_STOP|VRO_STATE_OPERATION_OPEN:
            {
                int32_t vro_operation_time = this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE
                        ? -(this->close_duration_)
                        : this->open_duration_;
                vro_update_positions(
                        current_time,
                        &vro_position,
                        &this->board_state_.vro.motor_position,
                        vro_operation_time);
                this->board_state_.vro.position = vro_position;
                this->board_state_.vro.operation = VRO_STATE_OPERATION_WAIT;
                update_state_sync = true;
                this->vro_operation_position_time_ = current_time;
                this->vro_operation_wait_duration_ = this->motor_security_duration_;
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_STOP:
            end = true;
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        default:
            break;
        }

        if (end) {
            this->board_state_.vro.operation = VRO_STATE_OPERATION_IDLE;
            update_state_sync = true;
            reset_timer= true;
            notify_state = true;
            notify_state_forced = true;
        }
        break;

    case VRO_STATE_MODE_SLAT:
        switch (this->board_state_.vro.operation)
        {
        case VRO_STATE_OPERATION_WAIT:
            delta_temp_time = timeDiff(
                    this->vro_operation_position_time_,
                    current_time);
            if (delta_temp_time >= (this->vro_operation_wait_duration_)) {
                this->board_state_.vro.operation &=~(VRO_STATE_OPERATION_WAIT);
                update_state_sync = true;
                if (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE) {
                    end = true;
                }
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_CLOSE:
        case VRO_STATE_OPERATION_OPEN:
            if (this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE) {
                vro_position -= VRO_STATE_POSITION_SLAT_STEP;
                this->board_state_.vro.motor_position += this->slat_orientation_close_unit_step_motor_position_;
            } else {
                vro_position += VRO_STATE_POSITION_SLAT_STEP;
                this->board_state_.vro.motor_position -= this->slat_orientation_open_unit_step_motor_position_;
            }
            this->board_state_.vro.position = vro_position;
            this->board_state_.vro.operation = VRO_STATE_OPERATION_WAIT;
            update_state_sync = true;
            this->vro_operation_position_time_ = current_time;
            this->vro_operation_wait_duration_ = this->motor_security_duration_;
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_STOP:
            this->board_state_.vro.operation = VRO_STATE_OPERATION_IDLE;
            update_state_sync = true;
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        default:
            break;
        }

        if (end) {
            if (this->board_state_.vro.target_position != VRO_STATE_POSITION_INVALID) {
                if (this->board_state_.vro.position < this->board_state_.vro.target_position) {
                    vro_process_command(
                            VRO_CMD_SLAT_OPEN,
                            this->board_state_.vro.target_position);
                } else if (this->board_state_.vro.position > this->board_state_.vro.target_position) {
                    vro_process_command(
                            VRO_CMD_SLAT_CLOSE,
                            this->board_state_.vro.target_position);
                } else {
                    this->board_state_.vro.target_position = VRO_STATE_POSITION_INVALID;
                }
            }

            update_state_sync = true;
            reset_timer= (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE);
            notify_state = true;
            notify_state_forced = true;
        } else {
            ready = (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE);
        }
        break;

    case VRO_STATE_MODE_BLIND_TO_SLAT:
        switch (this->board_state_.vro.operation)
        {
        case VRO_STATE_OPERATION_WAIT:
        case VRO_STATE_OPERATION_WAIT|VRO_STATE_OPERATION_CLOSE:
        case VRO_STATE_OPERATION_WAIT|VRO_STATE_OPERATION_OPEN:
        case VRO_STATE_OPERATION_WAIT|VRO_STATE_OPERATION_SLAT_ENTER:
            delta_temp_time = timeDiff(
                    this->vro_operation_position_time_,
                    current_time);
            if (delta_temp_time >= (this->vro_operation_wait_duration_)) {
                this->board_state_.vro.operation &=~(VRO_STATE_OPERATION_WAIT);
                update_state_sync = true;
                if (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE) {
                    end = true;
                } else {
                    this->vro_operation_begin_time_ = current_time;
                    this->vro_operation_position_time_ = this->vro_operation_begin_time_.load();
                }
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_SLAT_INIT:
            this->board_state_.vro.position = VRO_STATE_POSITION_99_PC;
            if (this->board_state_.vro.motor_position >= (int32_t)this->blind_to_slat_high_position_) {
                // Close, Open, Ori
                this->board_state_.vro.operation = VRO_STATE_OPERATION_CLOSE;
            } else {
                // Open, Ori
                this->board_state_.vro.operation = VRO_STATE_OPERATION_OPEN;
            }
            update_state_sync = true;
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_CLOSE:
        case VRO_STATE_OPERATION_OPEN:
            {
                int32_t vro_operation_time = this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE
                        ? -(this->close_duration_)
                        : this->open_duration_;

                delta_temp_time = timeDiff(
                        this->vro_operation_begin_time_,
                        current_time);
                if (delta_temp_time >= ((t_time)abs(vro_operation_time) + VRO_CMD_TIMEOUT)) {
                    // Safety timeout: position threshold was never reached.
                    timeout = true;
                    end = true;
                } else {
                    notify_state = true;

                    vro_update_positions(
                            current_time,
                            NULL,
                            &this->board_state_.vro.motor_position,
                            vro_operation_time);
                    update_state = true;
                    if (this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE) {
                        if (this->board_state_.vro.motor_position <= (int32_t)this->blind_to_slat_low_position_) {
                            this->board_state_.vro.operation = VRO_STATE_OPERATION_OPEN|VRO_STATE_OPERATION_WAIT;
                            update_state_sync = true;
                            this->vro_operation_begin_time_ = current_time;
                            this->vro_operation_position_time_ = this->vro_operation_begin_time_.load();
                            this->vro_operation_motor_position_ = VRO_STATE_POSITION_INVALID;
                            this->vro_operation_wait_duration_ = this->motor_security_duration_;
                        }
                    } else {
                        if (this->board_state_.vro.motor_position >= (int32_t)this->blind_to_slat_high_position_) {
                            // Ori
                            this->board_state_.vro.operation = VRO_STATE_OPERATION_SLAT_ENTER|VRO_STATE_OPERATION_WAIT;
                            update_state_sync = true;
                            // Reset Ori time
                            this->vro_operation_begin_time_ = current_time;
                            this->vro_operation_position_time_ = this->vro_operation_begin_time_.load();
                            this->vro_operation_motor_position_ = VRO_STATE_POSITION_INVALID;
                            this->vro_operation_wait_duration_ = this->motor_security_duration_;
                        }
                    }
                }
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_SLAT_ENTER:
            notify_state = true;

            vro_update_positions(
                    current_time,
                    NULL,
                    &this->board_state_.vro.motor_position,
                    -(this->close_duration_));
            update_state = true;

            delta_temp_time = timeDiff(
                    this->vro_operation_position_time_,
                    current_time);
            if ((delta_temp_time >= (this->slat_orientation_full_duration_ + VRO_CMD_TIMEOUT)) ||
                (this->board_state_.vro.motor_position <= (int32_t)(this->blind_to_slat_high_position_ - this->blind_to_slat_enter_step_motor_position_)))
            {
                this->board_state_.vro.operation = VRO_STATE_OPERATION_WAIT;
                update_state_sync = true;
                this->vro_operation_position_time_ = current_time;
                this->vro_operation_wait_duration_ = this->blind_to_slat_end_wait_duration_;
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        case VRO_STATE_OPERATION_STOP:
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        default:
            break;
        }

        if (end) {
            this->board_state_.vro.mode = VRO_STATE_MODE_SLAT;
            this->board_state_.vro.operation = VRO_STATE_OPERATION_IDLE;
            this->board_state_.vro.position = VRO_STATE_POSITION_OPEN;

            if (this->board_state_.vro.target_position != VRO_STATE_POSITION_INVALID) {
                if (this->board_state_.vro.position < this->board_state_.vro.target_position) {
                    vro_process_command(
                            VRO_CMD_SLAT_OPEN,
                            this->board_state_.vro.target_position);
                } else if (this->board_state_.vro.position > this->board_state_.vro.target_position) {
                    vro_process_command(
                            VRO_CMD_SLAT_CLOSE,
                            this->board_state_.vro.target_position);
                } else {
                    this->board_state_.vro.target_position = VRO_STATE_POSITION_INVALID;
                    update_state_sync = true;
                }
            } else {
                update_state_sync = true;
            }

            reset_timer= (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE);
            notify_state = true;
            notify_state_forced = true;
        } else {
            ready = (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE);
        }
        break;

    case VRO_STATE_MODE_SLAT_TO_BLIND:
        switch (this->board_state_.vro.operation)
        {
        case VRO_STATE_OPERATION_SLAT_EXIT:
        case VRO_STATE_OPERATION_SLAT_EXIT|VRO_STATE_OPERATION_CLOSE:
        case VRO_STATE_OPERATION_SLAT_EXIT|VRO_STATE_OPERATION_OPEN:
            notify_state = true;
            vro_update_positions(
                    current_time,
                    NULL,
                    &this->board_state_.vro.motor_position,
                    this->open_duration_);
            update_state = true;

            if (this->board_state_.vro.motor_position >= (int32_t)this->blind_to_slat_high_position_) {
                end = true;
            }
#ifdef DEBUG_VRO_STATUS
            update_debug_status = true;
#endif
            break;

        default:
            break;
        }

        if (end) {
            this->vro_operation_position_time_ = current_time;
            this->vro_operation_motor_position_ = VRO_STATE_POSITION_INVALID;
            this->board_state_.vro.mode = VRO_STATE_MODE_BLIND;
            this->board_state_.vro.operation &=~(VRO_STATE_OPERATION_SLAT_EXIT);
            update_state_sync = true;
            if (this->board_state_.vro.operation&VRO_STATE_OPERATION_CLOSE) {
                this->board_state_.vro.operation |= VRO_STATE_OPERATION_WAIT;
                this->vro_operation_wait_duration_ = this->motor_security_duration_;
            }
            this->board_state_.vro.position = this->board_state_.vro.motor_position;
            notify_state = true;
            notify_state_forced = true;
        } else {
            ready = (this->board_state_.vro.operation == VRO_STATE_OPERATION_IDLE);
        }
        break;

    case VRO_STATE_MODE_RESET:
        delta_temp_time = timeDiff(
                this->vro_operation_begin_time_,
                current_time);
        if (delta_temp_time >= (this->open_duration_ + VRO_CMD_TIMEOUT)) {
            timeout = true;
            this->board_state_.vro.mode = VRO_STATE_MODE_BLIND;
            this->board_state_.vro.operation = VRO_STATE_OPERATION_IDLE;
            this->board_state_.vro.position = VRO_STATE_POSITION_OPEN;
            this->board_state_.vro.motor_position = VRO_STATE_POSITION_OPEN;
            update_state_sync = true;
            reset_timer= true;
            notify_state = true;
            notify_state_forced = true;
        } else {
            ready = false;
        }
#ifdef DEBUG_VRO_STATUS
        update_debug_status = true;
#endif
        break;

    default:
        break;
    }

    this->vro_ready_ =  ready;

#ifdef DEBUG_VRO_STATUS
    if (update_debug_status) {
        ESP_LOGD(TAG, "vro_update_status(Ready:%d, Mode:%02x, Op:%02x, Pos:%ld, PosS:%ld, MotorPos:%ld, BeginTime:%lu, PosTime:%lu, DeltaTime:%lu, CurrentTime:%lu, Timeout:%d, Notify:%d, ResetTimer:%d)",
                ready,
                this->board_state_.vro.mode,
                this->board_state_.vro.operation,
                vro_position,
                this->board_state_.vro.position,
                this->board_state_.vro.motor_position,
                this->vro_operation_begin_time_.load(),
                this->vro_operation_position_time_.load(),
                delta_temp_time,
                current_time,
                timeout,
                notify_state,
                reset_timer);
    }
#endif

    if (reset_timer) {
        this->vro_operation_begin_time_ = 0;
        this->vro_operation_position_time_ = 0;
        this->vro_operation_motor_position_ = VRO_STATE_POSITION_INVALID;
        this->board_state_.vro.target_position = VRO_STATE_POSITION_INVALID;
        this->vro_operation_wait_duration_ = 0;
    }

    if (notify_state) {
        vro_notify_state(notify_state_forced);
    }

    if (update_state || update_state_sync) {
        vro_send_save_state_event(
                VRO_STATE_MODE_GET(this->board_state_.vro.mode),
                this->board_state_.vro.operation,
                this->board_state_.vro.position,
                this->board_state_.vro.motor_position,
                this->board_state_.vro.target_position,
                update_state_sync);
    }

out:
    return;
}

void
SuperGradhermetic::vro_update_positions(
        t_time current_time,
        int32_t* vro_position,
        int32_t* vro_motor_position,
        int32_t ref_operation_time)
{
    //    OPEN || CLOSE
    //    VRO_STATE_OPERATION_MASK
    STATIC_VAR_REINIT(t_time, delta_temp_time, 0);
    STATIC_VAR_REINIT(int32_t, delta_position, 0);

#ifdef DEBUG_VRO_BLIND_POSITION
    STATIC_VAR_REINIT(int32_t, previous_vro_position, vro_position ? *vro_position : VRO_STATE_POSITION_INVALID);
    STATIC_VAR_REINIT(int32_t, previous_vro_motor_position, vro_motor_position ? *vro_motor_position : VRO_STATE_POSITION_INVALID);
    STATIC_VAR_REINIT(t_time, previous_vro_operation_position_time, this->vro_operation_position_time_);
#endif

    if (this->vro_operation_position_time_ == 0) {
        this->vro_operation_position_time_ = current_time;
    }

    if (vro_motor_position != NULL && this->vro_operation_motor_position_ == VRO_STATE_POSITION_INVALID) {
        this->vro_operation_motor_position_ = *vro_motor_position;
    }

    delta_temp_time = timeDiff(
            this->vro_operation_position_time_,
            current_time);

    if (delta_temp_time > abs(ref_operation_time)) {
        delta_temp_time = abs(ref_operation_time);
    }

    delta_position = ((int32_t)(delta_temp_time * VRO_STATE_POSITION_SCALE)) / ref_operation_time;
    if (delta_position != 0) {
        *vro_motor_position = this->vro_operation_motor_position_ + delta_position;
        if (*vro_motor_position < (int32_t)VRO_STATE_POSITION_CLOSE) {
            *vro_motor_position = VRO_STATE_POSITION_CLOSE;
        }
        if (*vro_motor_position > (int32_t)VRO_STATE_POSITION_OPEN) {
            *vro_motor_position = VRO_STATE_POSITION_OPEN;
        }

        if (vro_position != NULL) {
            if (*vro_motor_position < VRO_STATE_POSITION_BLIND_10_PC) {
                *vro_position = ((int32_t)((*vro_motor_position * VRO_STATE_POSITION_10_PC) / VRO_STATE_POSITION_BLIND_10_PC));
                if ((*vro_position == (int32_t)VRO_STATE_POSITION_CLOSE) && (*vro_motor_position != (int32_t)VRO_STATE_POSITION_CLOSE)) {
                    *vro_position = VRO_STATE_POSITION_CLOSE + VRO_STATE_POSITION_1_PC;
                }
            } else {
                *vro_position = ((int32_t)(((*vro_motor_position - VRO_STATE_POSITION_BLIND_ZERO) * VRO_STATE_POSITION_SCALE) / VRO_STATE_POSITION_BLIND_RANGE));
            }
            if (*vro_position < (int32_t)VRO_STATE_POSITION_CLOSE) {
                *vro_position = VRO_STATE_POSITION_CLOSE;
            }
            if (*vro_position > (int32_t)VRO_STATE_POSITION_OPEN) {
                *vro_position = VRO_STATE_POSITION_OPEN;
            }
        }
    }

#ifdef DEBUG_VRO_BLIND_POSITION
    ESP_LOGD(TAG, "vro_update_positions(CurrentTime:%lu, PosTime:%lu, Pos:%ld, MotorPos:%ld, RefOpTime:%ld, DeltaTime:%lu, DeltaPos:%ld, NewPos:%ld, NewMotorPos:%ld)",
            current_time,
            previous_vro_operation_position_time,
            previous_vro_position,
            previous_vro_motor_position,
            ref_operation_time,
            delta_temp_time,
            delta_position,
            vro_position ? *vro_position : VRO_STATE_POSITION_INVALID,
            vro_motor_position ? *vro_motor_position : VRO_STATE_POSITION_INVALID);
#endif
}

void
SuperGradhermetic::vro_notify_state(
        bool force)
{
    STATIC_VAR_REINIT(bool, state_notified, false);
    STATIC_VAR_REINIT(cover::CoverOperation, cover_current_operation, cover::COVER_OPERATION_IDLE);
    STATIC_VAR_REINIT(float, cover_position, 0.0f);
    STATIC_VAR_REINIT(float, cover_tilt, 1.0f);
    STATIC_VAR_REINIT(int32_t, vro_position, this->board_state_.vro.position / BROKER_VRO_POSITION_FACTOR);
    STATIC_VAR_REINIT(int32_t, position, ((vro_position + BROKER_VRO_POSITION_HALF_STEP) / BROKER_VRO_POSITION_STEP) * BROKER_VRO_POSITION_STEP);
    STATIC_VAR_REINIT(int32_t, vro_motor_position, this->board_state_.vro.motor_position / BROKER_VRO_MOTOR_POSITION_FACTOR);
    STATIC_VAR_REINIT(int32_t, vro_target_position, this->board_state_.vro.target_position / BROKER_VRO_TARGET_POSITION_FACTOR);

    if (position > (int32_t)VRO_STATE_POSITION_OPEN) {
        position = VRO_STATE_POSITION_OPEN;
    }

    if (position < (int32_t)VRO_STATE_POSITION_CLOSE) {
        position = VRO_STATE_POSITION_CLOSE;
    }

    switch (this->board_state_.vro.operation)
    {
    case VRO_STATE_OPERATION_WAIT:
        cover_current_operation = cover::COVER_OPERATION_IDLE;
        break;

    case VRO_STATE_OPERATION_CLOSE:
    case VRO_STATE_OPERATION_CLOSE|VRO_STATE_OPERATION_SLAT_EXIT:
    case VRO_STATE_OPERATION_CLOSE|VRO_STATE_OPERATION_WAIT:
        cover_current_operation = cover::COVER_OPERATION_CLOSING;
        break;

    case VRO_STATE_OPERATION_OPEN:
    case VRO_STATE_OPERATION_SLAT_INIT:
    case VRO_STATE_OPERATION_SLAT_ENTER:
    case VRO_STATE_OPERATION_SLAT_ENTER|VRO_STATE_OPERATION_WAIT:
    case VRO_STATE_OPERATION_OPEN|VRO_STATE_OPERATION_SLAT_EXIT:
    case VRO_STATE_OPERATION_OPEN|VRO_STATE_OPERATION_WAIT:
        cover_current_operation = cover::COVER_OPERATION_OPENING;
        break;

    case VRO_STATE_OPERATION_STOP:
    case VRO_STATE_OPERATION_IDLE:
    default:
        cover_current_operation = cover::COVER_OPERATION_IDLE;
        // if (vro_mode == BROKER_VRO_MODE_BLIND &&
        //     position == 100)
        // {
        //     cover_position = cover::COVER_OPEN;
        // }
        // else if (vro_mode == BROKER_VRO_MODE_BLIND &&
        //     position == 0)
        // {
        //     cover_position = cover::COVER_CLOSED;
        // }
        break;
    }

    switch (this->board_state_.vro.mode)
    {
    case VRO_STATE_MODE_SLAT:
    case VRO_STATE_MODE_BLIND_TO_SLAT:
        cover_tilt = position/100.0f;
        if (position == 0) {
            cover_position = cover::COVER_CLOSED + 0.01f;
        } else if (position == 100) {
            cover_position = cover::COVER_OPEN - 0.01f;
        } else {
            cover_position = cover_tilt;
        }
        break;

    case VRO_STATE_MODE_BLIND:
    case VRO_STATE_MODE_SLAT_TO_BLIND:
    default:
        cover_tilt = cover::COVER_CLOSED + 0.01f;
        cover_position = position/100.0f;
        if (vro_position > 0 && cover_position < 0.01f) {
            cover_position = 0.01f;
        }
        break;
    }

    if (force ||
        this->cover_previous_operation_ != cover_current_operation ||
        this->cover_previous_position_ != cover_position ||
        this->cover_previous_tilt_ != cover_tilt)
    {
        this->cover_previous_operation_ = cover_current_operation;
        this->cover_previous_position_ = cover_position;
        this->cover_previous_tilt_ = cover_tilt;
        vro_send_cover_event(
                cover_current_operation,
                cover_position,
                cover_tilt);
        state_notified = true;
    }

    if (force || this->previous_mode_ != this->board_state_.vro.mode) {
        this->previous_mode_ = this->board_state_.vro.mode;
        vro_send_mode_event(this->board_state_.vro.mode);
        state_notified = true;
    }
    if (force || this->previous_operation_ != this->board_state_.vro.operation) {
        this->previous_operation_ = this->board_state_.vro.operation;
        vro_send_operation_event(this->board_state_.vro.operation);
        state_notified = true;
    }
    if (force || this->previous_position_ != vro_position) {
        this->previous_position_ = vro_position;
        vro_send_position_event(vro_position);
        state_notified = true;
    }
    if (force || this->previous_motor_position_ != vro_motor_position) {
        this->previous_motor_position_ = vro_motor_position;
        vro_send_motor_position_event(vro_motor_position);
        state_notified = true;
    }
    if (force || this->previous_target_position_ != vro_target_position) {
        this->previous_target_position_ = vro_target_position;
        vro_send_target_position_event(vro_target_position);
        state_notified = true;
    }

    if (state_notified) {
        this->vro_push_state_time_ = timeGet();
    }
}

void
SuperGradhermetic::vro_send_command(
        uint32_t cmd,
        uint32_t val)
{
    // ESP_LOGD(TAG, "vro_send_command(Cmd:%d, Val:%d)", cmd, val);
    static t_VroCommandMessage message;
    if (uxQueueSpacesAvailable(this->vro_cmd_queue_) == 0) {
        xQueueReceive(this->vro_cmd_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroCommandMsgType::COMMAND;
    message.cmd = cmd;
    message.val = val;
    xQueueSend(this->vro_cmd_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_send_save_state_event(
        uint8_t mode,
        uint8_t operation,
        int32_t position,
        int32_t motor_position,
        int32_t target_position,
        bool sync)
{
    // ESP_LOGD(TAG, "vro_send_save_state_event()");
    static t_VroStateMessage message;
    if (uxQueueSpacesAvailable(this->vro_event_queue_) == 0) {
        xQueueReceive(this->vro_event_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroStateMsgType::SAVE_STATE;
    message.state.save.mode = mode;
    message.state.save.operation = operation;
    message.state.save.position = position;
    message.state.save.motor_position = motor_position;
    message.state.save.target_position = target_position;
    message.state.save.sync = sync;
    xQueueSend(this->vro_event_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_send_cover_event(
        cover::CoverOperation cover_operation,
        float cover_position,
        float cover_tilt)
{
    // ESP_LOGD(TAG, "vro_send_cover_event(Operation:%d, Position:%.2f, Tilt:%.2f)",
    //         cover_operation,
    //         cover_position,
    //         cover_tilt);
    static t_VroStateMessage message;
    if (uxQueueSpacesAvailable(this->vro_event_queue_) == 0) {
        xQueueReceive(this->vro_event_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroStateMsgType::COVER_STATE_UPDATE;
    message.state.cover.operation = cover_operation;
    message.state.cover.position = cover_position;
    message.state.cover.tilt = cover_tilt;
    xQueueSend(this->vro_event_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_send_mode_event(
        uint8_t mode)
{
    // ESP_LOGD(TAG, "vro_send_mode_event(Mode:%02x)", mode);
    static t_VroStateMessage message;
    if (uxQueueSpacesAvailable(this->vro_event_queue_) == 0) {
        xQueueReceive(this->vro_event_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroStateMsgType::MODE_UPDATE;
    message.state.mode = mode;
    xQueueSend(this->vro_event_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_send_operation_event(
        uint8_t operation)
{
    // ESP_LOGD(TAG, "vro_send_operation_event(Operation:%02x)", operation);
    static t_VroStateMessage message;
    if (uxQueueSpacesAvailable(this->vro_event_queue_) == 0) {
        xQueueReceive(this->vro_event_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroStateMsgType::OPERATION_UPDATE;
    message.state.operation = operation;
    xQueueSend(this->vro_event_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_send_position_event(
        int32_t position)
{
    // ESP_LOGD(TAG, "vro_send_position_event(Position:%d)", position);
    static t_VroStateMessage message;
    if (uxQueueSpacesAvailable(this->vro_event_queue_) == 0) {
        xQueueReceive(this->vro_event_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroStateMsgType::POSITION_UPDATE;
    message.state.position = position;
    xQueueSend(this->vro_event_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_send_motor_position_event(
        int32_t motor_position)
{
    // ESP_LOGD(TAG, "vro_send_motor_position_event(MotorPosition:%d)", motor_position);
    static t_VroStateMessage message;
    if (uxQueueSpacesAvailable(this->vro_event_queue_) == 0) {
        xQueueReceive(this->vro_event_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroStateMsgType::MOTOR_POSITION_UPDATE;
    message.state.position = motor_position;
    xQueueSend(this->vro_event_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_send_target_position_event(
        int32_t target_position)
{
    // ESP_LOGD(TAG, "vro_send_target_position_event(TargetPosition:%d)", target_position);
    static t_VroStateMessage message;
    if (uxQueueSpacesAvailable(this->vro_event_queue_) == 0) {
        xQueueReceive(this->vro_event_queue_, &message, (TickType_t)0);
        //ESP_LOGW(TAG, "Message queue was full. Discarded oldest message.");
    }
    message.reset();
    message.type = VroStateMsgType::TARGET_POSITION_UPDATE;
    message.state.position = target_position;
    xQueueSend(this->vro_event_queue_, &message, (TickType_t)0);
}

void
SuperGradhermetic::vro_handle_events()
{
    // Handler executed on MAIN loop.

    STATIC_VAR_REINIT(uint8_t, queue_receive_count, 0);
    static char vro_event_buf[32];  // Reusable buffer to avoid heap allocation from std::format

    static t_VroStateMessage received_message;
    // Get messages from queue
    while (xQueueReceive(this->vro_event_queue_, &received_message, (TickType_t)0) == pdTRUE) {
        queue_receive_count++;
        switch (received_message.type)
        {
        case VroStateMsgType::SAVE_STATE:
            {
                save_board_state(
                        received_message.state.save.mode,
                        received_message.state.save.operation,
                        received_message.state.save.position,
                        received_message.state.save.motor_position,
                        received_message.state.save.target_position,
                        received_message.state.save.sync);
            }
            break;
        case VroStateMsgType::COVER_STATE_UPDATE:
            {
                if (cover_ != nullptr) {
                    cover_->update_state(
                            received_message.state.cover.operation,
                            received_message.state.cover.position,
                            received_message.state.cover.tilt);
                }
            }
            break;
        case VroStateMsgType::MODE_UPDATE:
            {
                auto mode_it = this->text_sensors_.find("mode_sensor");
                if (mode_it != this->text_sensors_.end()) {
                    snprintf(
                            vro_event_buf,
                            sizeof(vro_event_buf),
                            "0x%02x",
                            (unsigned)received_message.state.mode);
                    mode_it->second->publish_state(vro_event_buf);
                }
            }
            break;
        case VroStateMsgType::OPERATION_UPDATE:
            {
                auto operation_it = this->text_sensors_.find("operation_sensor");
                if (operation_it != this->text_sensors_.end()) {
                    snprintf(
                            vro_event_buf,
                            sizeof(vro_event_buf),
                            "0x%02x",
                            (unsigned)received_message.state.operation);
                    operation_it->second->publish_state(vro_event_buf);
                }
            }
            break;
        case VroStateMsgType::POSITION_UPDATE:
            {
                auto position_it = this->text_sensors_.find("position_sensor");
                if (position_it != this->text_sensors_.end()) {
                    snprintf(
                            vro_event_buf,
                            sizeof(vro_event_buf),
                            "%ld/" XSTR(BROKER_VRO_POSITION_FORMAT_SCALE),
                            received_message.state.position);
                    position_it->second->publish_state(vro_event_buf);
                }
            }
            break;
        case VroStateMsgType::MOTOR_POSITION_UPDATE:
            {
                auto motor_position_it = this->text_sensors_.find("motor_position_sensor");
                if (motor_position_it != this->text_sensors_.end()) {
                    snprintf(
                            vro_event_buf,
                            sizeof(vro_event_buf),
                            "%ld/" XSTR(BROKER_VRO_MOTOR_POSITION_FORMAT_SCALE),
                            received_message.state.position);
                    motor_position_it->second->publish_state(vro_event_buf);
                }
            }
            break;
        case VroStateMsgType::TARGET_POSITION_UPDATE:
            {
                auto target_position_it = this->text_sensors_.find("target_position_sensor");
                if (target_position_it != this->text_sensors_.end()) {
                    if (received_message.state.position == BROKER_VRO_TARGET_POSITION_INVALID) {
                        target_position_it->second->publish_state("-");
                    } else {
                        snprintf(
                                vro_event_buf,
                                sizeof(vro_event_buf),
                                "%ld/" XSTR(BROKER_VRO_TARGET_POSITION_FORMAT_SCALE),
                                received_message.state.position);
                        target_position_it->second->publish_state(vro_event_buf);
                    }
                }
            }
            break;
        default:
#ifdef DEBUG_VRO_STATUS
            ESP_LOGW(TAG, "Unknown VRO message type received: %d", get_underlying(received_message.type));
#endif
            break;
        }
        received_message.reset();
        if (queue_receive_count >= VRO_EVENT_QUEUE_RCV_COUNT_PER_LOOP) {
#ifdef DEBUG_VRO_STATUS
            ESP_LOGW(TAG, "Limit VRO Event queue processing in loop.");
#endif
            break;
        }
    }
}

}  // namespace esphome::supergradhermetic
