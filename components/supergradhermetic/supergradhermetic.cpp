#include "supergradhermetic.h"
#include "cover/supergradhermetic_cover.h"


namespace esphome::supergradhermetic {

static const char *const TAG = "supergradhermetic";


void
SuperGradhermetic::set_blind_configuration(
        uint32_t open_duration,
        uint32_t close_duration,
        uint32_t closed_blind_to_slat_low_position_duration,
        uint32_t closed_blind_to_slat_high_position_duration,
        uint32_t slat_orientation_unit_duration,
        uint32_t slat_orientation_full_duration,
        uint32_t blind_to_slat_end_wait_duration,
        uint32_t motor_security_duration)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_blind_configuration...");
#endif

    this->open_duration_ = open_duration;
    this->close_duration_ = close_duration;
    this->closed_blind_to_slat_low_position_duration_ = closed_blind_to_slat_low_position_duration;
    this->closed_blind_to_slat_high_position_duration_ = closed_blind_to_slat_high_position_duration;
    this->slat_orientation_unit_duration_ = slat_orientation_unit_duration;
    this->slat_orientation_full_duration_ = slat_orientation_full_duration;
    this->blind_to_slat_end_wait_duration_ = blind_to_slat_end_wait_duration;
    this->motor_security_duration_ = motor_security_duration;

    this->blind_to_slat_low_position_ = (uint32_t)((((t_time)(this->closed_blind_to_slat_low_position_duration_)) * VRO_STATE_POSITION_SCALE) / this->open_duration_);
    this->blind_to_slat_high_position_ = (uint32_t)((((t_time)(this->closed_blind_to_slat_high_position_duration_)) * VRO_STATE_POSITION_SCALE) / this->open_duration_);

    this->blind_to_slat_enter_step_motor_position_ = (uint32_t)(((t_time)(this->slat_orientation_full_duration_) * VRO_STATE_POSITION_SCALE) / this->open_duration_);
    this->slat_orientation_close_unit_step_motor_position_ = (uint32_t)((((t_time)(this->slat_orientation_full_duration_) / VRO_STATE_POSITION_SLAT_STEP_NB) * VRO_STATE_POSITION_SCALE) / this->open_duration_);
    this->slat_orientation_open_unit_step_motor_position_ = (uint32_t)((((t_time)(this->slat_orientation_full_duration_) / VRO_STATE_POSITION_SLAT_STEP_NB) * VRO_STATE_POSITION_SCALE) / this->open_duration_);

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_blind_configuration OK");
#endif
}

void
SuperGradhermetic::set_isg_relays_gpio(
        InternalGPIOPin* isg_relay_a_gpio,
        InternalGPIOPin* isg_relay_b_gpio)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_isg_relays_gpio...");
#endif

#ifdef USE_ESP32
    this->isg_relay_a_gpio_ = static_cast<esphome::esp32::ESP32InternalGPIOPin*>(isg_relay_a_gpio);
    this->isg_relay_b_gpio_ = static_cast<esphome::esp32::ESP32InternalGPIOPin*>(isg_relay_b_gpio);
#else
    this->isg_relay_a_gpio_ = isg_relay_a_gpio;
    this->isg_relay_b_gpio_ = isg_relay_b_gpio;
#endif

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_isg_relays_gpio OK");
#endif
}

void
SuperGradhermetic::set_blind_buttons_gpio(
        InternalGPIOPin* blind_button_up_gpio,
        InternalGPIOPin* blind_button_down_gpio)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_blind_buttons_gpio...");
#endif

    this->blind_button_up_gpio_ = blind_button_up_gpio;
    this->blind_button_down_gpio_ = blind_button_down_gpio;

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_blind_buttons_gpio OK");
#endif
}

void
SuperGradhermetic::set_door_window_sensor_detect_gpio(
        InternalGPIOPin* door_window_sensor_detect_gpio)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_door_window_sensor_detect_gpio...");
#endif

    this->door_window_sensor_detect_gpio_ = door_window_sensor_detect_gpio;

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_door_window_sensor_detect_gpio OK");
#endif
}

void
SuperGradhermetic::set_door_window_sensor_tamper_gpio(
        InternalGPIOPin* door_window_sensor_tamper_gpio)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_door_window_sensor_tamper_gpio...");
#endif

    this->door_window_sensor_tamper_gpio_ = door_window_sensor_tamper_gpio;

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::set_door_window_sensor_tamper_gpio OK");
#endif
}

void
SuperGradhermetic::setup()
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::setup...");
#endif

    // Buttons Queue
    this->buttons_event_queue_ = xQueueCreate(
            BTN_EVENT_QUEUE_SIZE,
            sizeof(t_BtnStateMessage));

    // DWS Queue
    this->dws_event_queue_ = xQueueCreate(
            DW_SENSOR_EVENT_QUEUE_SIZE,
            sizeof(t_DwsStateMessage));

    // VRO Queues
    this->vro_cmd_queue_ = xQueueCreate(
            VRO_CMD_QUEUE_SIZE,
            sizeof(t_VroCommandMessage));
    this->vro_event_queue_ = xQueueCreate(
            VRO_EVENT_QUEUE_SIZE,
            sizeof(t_VroStateMessage));

    // Buttons
    buttons_setup();

    // DWS
    dws_setup();

    // VRO setup
    vro_setup();

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::setup OK");
#endif
}


void
SuperGradhermetic::dump_config()
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGCONFIG(TAG, "SuperGradhermetic::dump_config...");

    ESP_LOGCONFIG(TAG,
            "  Config:\n"
            "    Default Slat Orientation: %lu",
            this->board_state_.config.default_slat_orientation);

    ESP_LOGCONFIG(TAG,
            "  SuperGradhermetic timings:\n"
            "    Open duration: %lu ms\n"
            "    Close duration: %lu ms\n"
            "    Closed blind to slat low position duration: %lu ms\n"
            "    Closed blind to slat high position duration: %lu ms\n"
            "    Slat orientation unit duration: %lu ms\n"
            "    Slat orientation full duration: %lu ms\n"
            "    Motor security duration: %lu ms\n",
            this->open_duration_,
            this->close_duration_,
            this->closed_blind_to_slat_low_position_duration_,
            this->closed_blind_to_slat_high_position_duration_,
            this->slat_orientation_unit_duration_,
            this->slat_orientation_full_duration_,
            this->motor_security_duration_);

    ESP_LOGCONFIG(TAG,
            "  SuperGradhermetic calculated positions:\n"
            "    Blind to slat low position: %lu\n"
            "    Blind to slat high position: %lu\n"
            "    Blind to slat enter step motor position: %lu\n"
            "    Slat orientation close unit step motor position: %lu\n"
            "    Slat orientation open unit step motor position: %lu\n",
            this->blind_to_slat_low_position_,
            this->blind_to_slat_high_position_,
            this->blind_to_slat_enter_step_motor_position_,
            this->slat_orientation_close_unit_step_motor_position_,
            this->slat_orientation_open_unit_step_motor_position_);

    ESP_LOGCONFIG(TAG, "  GPIO configuration:");
    char raw_buffer[GPIO_SUMMARY_MAX_LEN];
    std::span<char, GPIO_SUMMARY_MAX_LEN> buffer(raw_buffer);

    if (this->isg_relay_a_gpio_ != nullptr) {
        this->isg_relay_a_gpio_->dump_summary(buffer.data(), buffer.size());
        ESP_LOGCONFIG(TAG, "    ISG Relay A: %s", raw_buffer);
    }
    if (this->isg_relay_b_gpio_ != nullptr) {
        this->isg_relay_b_gpio_->dump_summary(buffer.data(), buffer.size());
        ESP_LOGCONFIG(TAG, "    ISG Relay B: %s", raw_buffer);
    }
    if (this->blind_button_up_gpio_ != nullptr) {
        this->blind_button_up_gpio_->dump_summary(buffer.data(), buffer.size());
        ESP_LOGCONFIG(TAG, "    Blind Button Up: %s", raw_buffer);
    }
    if (this->blind_button_down_gpio_ != nullptr) {
        this->blind_button_down_gpio_->dump_summary(buffer.data(), buffer.size());
        ESP_LOGCONFIG(TAG, "    Blind Button Down: %s", raw_buffer);
    }
    if (this->door_window_sensor_detect_gpio_ != nullptr) {
        this->door_window_sensor_detect_gpio_->dump_summary(buffer.data(), buffer.size());
        ESP_LOGCONFIG(TAG, "    Door/Window Sensor Detect: %s", raw_buffer);
    }
    if (this->door_window_sensor_tamper_gpio_ != nullptr) {
        this->door_window_sensor_tamper_gpio_->dump_summary(buffer.data(), buffer.size());
        ESP_LOGCONFIG(TAG, "    Door/Window Sensor Tamper: %s", raw_buffer);
    }

    ESP_LOGCONFIG(TAG,
            "  Board State:\n"
            "    Mode: %u\n"
            "    Operation: %u\n"
            "    Position: %ld\n"
            "    Motor position: %ld\n"
            "    Target position: %ld\n",
            this->board_state_.vro.mode,
            this->board_state_.vro.operation,
            this->board_state_.vro.position,
            this->board_state_.vro.motor_position,
            this->board_state_.vro.target_position);

    ESP_LOGCONFIG(TAG, "SuperGradhermetic::dump_config OK");
#endif
}


void
SuperGradhermetic::register_binary_sensor(
        binary_sensor::BinarySensor* obj,
        const std::string& key)
{
    if (obj != nullptr) {
        this->binary_sensors_[key] = obj;
    }
}

void
SuperGradhermetic::register_button(
        button::Button* obj,
        const std::string& key)
{
    if (obj != nullptr) {
        this->buttons_[key] = obj;
    }
}

void
SuperGradhermetic::register_cover(
        SuperGradhermeticCover* obj)
{
    if (obj != nullptr) {
        this->cover_ = obj;
    }
}

void
SuperGradhermetic::register_text_sensor(
        text_sensor::TextSensor* obj,
        const std::string& key)
{
    if (obj != nullptr) {
        this->text_sensors_[key] = obj;
    }
}


// Preferences management

// Random 32bit value; If this changes existing restore preferences are invalidated
static const uint32_t RESTORE_STATE_VERSION = 0x848EA6ADUL;

void
SuperGradhermetic::load_board_vro_state(
        SuperGradhermeticVroState& state)
{
    this->board_state_.vro = state;
}

void
SuperGradhermetic::save_board_state(
        uint8_t mode,
        uint8_t operation,
        int32_t position,
        int32_t motor_position,
        int32_t target_position,
        bool sync)
{
    if (this->cover_ != nullptr) {
        this->cover_->save_board_vro_state(
                mode,
                operation,
                position,
                motor_position,
                target_position,
                sync);
    }
}


void
SuperGradhermetic::loop()
{
#ifdef DEBUG_ESPHOME_SGH
    // ESP_LOGVV(TAG, "SuperGradhermetic::loop...");
#endif

    // Buttons
    buttons_handle_events();

    // DWS
    dws_handle_events();

    // VRO
    vro_handle_events();

    vro_handle_commands();

#ifdef DEBUG_ESPHOME_SGH
    // ESP_LOGVV(TAG, "SuperGradhermetic::loop OK");
#endif
}


void
SuperGradhermetic::action_cover_open()
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_open...");
#endif

    vro_send_command(VRO_CMD_OPEN);

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_open OK");
#endif
}

void
SuperGradhermetic::action_cover_close()
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_close...");
#endif

    vro_send_command(VRO_CMD_CLOSE);

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_close OK");
#endif
}

void
SuperGradhermetic::action_cover_stop()
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_stop...");
#endif

    vro_send_command(VRO_CMD_STOP);

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_stop OK");
#endif
}

void
SuperGradhermetic::action_cover_position(
        uint32_t position)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_position...");
#endif

    // Ensure the input is within valid bounds [0, VRO_STATE_POSITION_OPEN=1000]
    position = (position > VRO_STATE_POSITION_OPEN) ? VRO_STATE_POSITION_OPEN : position;

    vro_send_command(
            VRO_CMD_BLIND_VAL,
            position);

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_position OK");
#endif
}

void
SuperGradhermetic::action_cover_orientation(
        uint32_t tiltPosition)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_orientation...");
#endif

    // Ensure the input is within valid bounds [VRO_STATE_POSITION_CLOSE, VRO_STATE_POSITION_OPEN=1000]
    tiltPosition = clamp(tiltPosition, (uint32_t)(VRO_STATE_POSITION_CLOSE), (uint32_t)(VRO_STATE_POSITION_OPEN));

    vro_send_command(
            VRO_CMD_SLAT_VAL,
            tiltPosition);

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_orientation OK");
#endif
}

void
SuperGradhermetic::action_cover_default_orientation(
        uint32_t tiltPosition)
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_default_orientation... %ld", tiltPosition);
#endif

    // Ensure the input is within valid bounds [BROKER_VRO_POSITION_CLOSE, BROKER_VRO_POSITION_OPEN]
    tiltPosition = clamp(tiltPosition, (uint32_t)(BROKER_VRO_POSITION_CLOSE), (uint32_t)(BROKER_VRO_POSITION_OPEN));

    board_state_.config.default_slat_orientation = tiltPosition * BROKER_VRO_POSITION_FACTOR;

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_default_orientation OK");
#endif
}

void
SuperGradhermetic::action_cover_reset()
{
#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_reset...");
#endif

    vro_send_command(VRO_CMD_RESET);

#ifdef DEBUG_ESPHOME_SGH
    ESP_LOGV(TAG, "SuperGradhermetic::action_cover_reset OK");
#endif
}


}  // namespace esphome::supergradhermetic
