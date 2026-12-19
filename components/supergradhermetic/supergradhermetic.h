#pragma once

#include <algorithm>
#include <atomic>
#include <map>

#include "esphome/core/component.h"
#include "esphome/core/gpio.h"
#ifdef USE_ESP32
  #include "esphome/components/esp32/gpio.h"
#endif
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/button/button.h"
#include "esphome/components/cover/cover.h"
#include "esphome/components/text_sensor/text_sensor.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/timers.h"

#include "esp_timer.h"

#include "supergradhermetic_common.h"
#include "supergradhermetic_utils.h"
#include "supergradhermetic_timer.h"


NS_FWD_DECL(esphome::supergradhermetic, class SuperGradhermeticCover);

namespace esphome::supergradhermetic {

/// Struct used to save the state of the climate device in restore memory.
/// Make sure to update RESTORE_STATE_VERSION when changing the struct entries.

struct SuperGradhermeticConfig
{
    uint32_t default_slat_orientation = BROKER_DEFAULT_SLATE_ORIENTATION * BROKER_VRO_POSITION_FACTOR;
};

struct SuperGradhermeticVroPrefMode
{
    uint8_t mode = VRO_STATE_MODE_BLIND;
};

struct SuperGradhermeticVroPrefOperation
{
    uint8_t operation = VRO_STATE_OPERATION_IDLE;
};

struct SuperGradhermeticVroPrefPosition
{
    int32_t position = VRO_STATE_POSITION_OPEN;
};

struct SuperGradhermeticVroPrefMotorPosition
{
    int32_t motor_position = VRO_STATE_POSITION_OPEN;
};

struct SuperGradhermeticVroPrefTargetPosition
{
    int32_t target_position = VRO_STATE_POSITION_INVALID;
};

struct SuperGradhermeticVroState
{
    uint8_t mode = VRO_STATE_MODE_BLIND;
    uint8_t operation = VRO_STATE_OPERATION_IDLE;
    int32_t position = VRO_STATE_POSITION_OPEN;
    int32_t motor_position = VRO_STATE_POSITION_OPEN;
    int32_t target_position = VRO_STATE_POSITION_INVALID;
};

struct SuperGradhermeticDwsState
{
    // DWS
    uint8_t detect_state = 0xFF;
    uint8_t tamper_state = 0xFF;
};

struct SuperGradhermeticState
{
    SuperGradhermeticConfig config;
    SuperGradhermeticVroState vro;
    SuperGradhermeticDwsState dws;
};


class SuperGradhermetic
:
        public Component
{
public:
    void
    set_blind_configuration(
            uint32_t open_duration,
            uint32_t close_duration,
            uint32_t closed_blind_to_slat_low_position_duration,
            uint32_t closed_blind_to_slat_high_position_duration,
            uint32_t slat_orientation_unit_duration,
            uint32_t slat_orientation_full_duration,
            uint32_t blind_to_slat_end_wait_duration,
            uint32_t motor_security_duration);

    void
    set_isg_relays_gpio(
            InternalGPIOPin* isg_relay_a_gpio,
            InternalGPIOPin* isg_relay_b_gpio);

    void
    set_blind_buttons_gpio(
            InternalGPIOPin* blind_button_up_gpio,
            InternalGPIOPin* blind_button_down_gpio);

    void
    set_door_window_sensor_detect_gpio(
            InternalGPIOPin* door_window_sensor_detect_gpio);

    void
    set_door_window_sensor_tamper_gpio(
            InternalGPIOPin* door_window_sensor_tamper_gpio);


    void
    register_binary_sensor(
            binary_sensor::BinarySensor* obj,
            const std::string& key);

    void
    register_button(
            button::Button* obj,
            const std::string& key);

    void
    register_cover(
            SuperGradhermeticCover* obj);

    void
    register_text_sensor(
            text_sensor::TextSensor* obj,
            const std::string& key);


public:
    void
    setup()
    override;

    void
    dump_config()
    override;

    void
    loop()
    override;


public:
    void
    load_board_vro_state(
            SuperGradhermeticVroState& state);


public:
    void
    action_cover_open();

    void
    action_cover_close();

    void
    action_cover_stop();

    void
    action_cover_position(
            uint32_t position);

    void
    action_cover_orientation(
            uint32_t tiltPosition);

    void
    action_cover_default_orientation(
            uint32_t tiltPosition);

    void
    action_cover_reset();


protected:
    // Preferences management
    void
    save_board_state(
            uint8_t mode,
            uint8_t operation,
            int32_t position,
            int32_t motor_position,
            int32_t target_position,
            bool sync);


    // Buttons management
    static void
    buttons_down_isr(
            SuperGradhermetic* sg);

    static void
    buttons_up_isr(
            SuperGradhermetic* sg);

    static void
    buttons_timer_cb(
            void* arg);

    void
    buttons_setup();

    void
    buttons_send_event(
            BtnMsgType type,
            uint8_t state,
            bool in_isr,
            bool* yield = nullptr);

    void
    buttons_handle_events();


    // Door/window sensor management
    static void
    dws_detect_isr(
            SuperGradhermetic* sgh);

    static void
    dws_tamper_isr(
            SuperGradhermetic* sgh);

    static void
    dws_timer_cb(
            void* arg);

    void
    dws_setup();

    void
    dws_send_event(
            DwsMsgType type,
            bool state,
            bool in_isr,
            bool* yield = nullptr);

    void
    dws_handle_events();


    // VRO management
    static void
    vro_relay_timer_cb(
            void* arg);

    void
    vro_isg_relay_command(
            bool enable,
            uint32_t command);

    void
    vro_setup();

    void
    vro_process_command(
            uint32_t cmd,
            uint32_t val = VRO_CMD_VAL_NONE);

    void
    vro_update_status();

    void
    vro_update_positions(
            t_time current_time,
            int32_t* vro_position,
            int32_t* vro_motor_position,
            int32_t ref_operation_time);

    void
    vro_notify_state(
            bool force);

    void
    vro_send_command(
            uint32_t cmd,
            uint32_t val = VRO_CMD_VAL_NONE);

    void
    vro_handle_commands();

    void
    vro_send_save_state_event(
            uint8_t mode,
            uint8_t operation,
            int32_t position,
            int32_t motor_position,
            int32_t target_position,
            bool sync = false);

    void
    vro_send_cover_event(
            cover::CoverOperation cover_operation,
            float cover_position,
            float cover_tilt);

    void
    vro_send_mode_event(
            uint8_t mode);

    void
    vro_send_operation_event(
            uint8_t operation);

    void
    vro_send_position_event(
            int32_t position);

    void
    vro_send_motor_position_event(
            int32_t motor_position);

    void
    vro_send_target_position_event(
            int32_t target_position);

    void
    vro_handle_events();


protected:
    // Configuration variables
    uint32_t open_duration_ = 0;
    uint32_t close_duration_ = 0;
    uint32_t closed_blind_to_slat_low_position_duration_ = 0;
    uint32_t closed_blind_to_slat_high_position_duration_ = 0;
    uint32_t slat_orientation_unit_duration_ = 0;
    uint32_t slat_orientation_full_duration_ = 0;
    uint32_t blind_to_slat_end_wait_duration_ = 0;
    uint32_t motor_security_duration_ = 0;

    uint32_t blind_to_slat_low_position_ = 0;
    uint32_t blind_to_slat_high_position_ = 0;
    uint32_t blind_to_slat_enter_step_motor_position_ = 0;
    uint32_t slat_orientation_close_unit_step_motor_position_ = 0;
    uint32_t slat_orientation_open_unit_step_motor_position_ = 0;

    // GPIOs
#ifdef USE_ESP32
    esphome::esp32::ESP32InternalGPIOPin* isg_relay_a_gpio_ = nullptr;
    esphome::esp32::ESP32InternalGPIOPin* isg_relay_b_gpio_ = nullptr;
#else
    InternalGPIOPin* isg_relay_a_gpio_ = nullptr;
    InternalGPIOPin* isg_relay_b_gpio_ = nullptr;
#endif
    InternalGPIOPin* blind_button_up_gpio_ = nullptr;
    InternalGPIOPin* blind_button_down_gpio_ = nullptr;
    InternalGPIOPin* door_window_sensor_detect_gpio_ = nullptr;
    InternalGPIOPin* door_window_sensor_tamper_gpio_ = nullptr;

    // Registered components
    std::map<std::string, binary_sensor::BinarySensor*> binary_sensors_;
    std::map<std::string, button::Button*> buttons_;
    SuperGradhermeticCover* cover_ = nullptr;
    std::map<std::string, text_sensor::TextSensor*> text_sensors_;

    // State variables
    SuperGradhermeticState board_state_;

    // Buttons state variables
    QueueHandle_t buttons_event_queue_ = nullptr;
    std::atomic_bool buttons_isr_change_ = false;
    SghTimerHandle_t* buttons_timer_ = nullptr;
    std::atomic_uint32_t buttons_reg_read_count_ = 0;
    std::atomic_uint8_t buttons_down_state_reg_ = 0;
    std::atomic_uint8_t buttons_up_state_reg_ = 0;
    std::atomic_uint8_t buttons_read_state_new_ = 0;
    std::atomic_uint8_t buttons_read_state_ = 0;
    std::atomic_uint8_t buttons_main_state_ = BTN_STATE_NONE;
    std::atomic_uint64_t buttons_main_state_time_start_ = 0;
    std::atomic_uint64_t buttons_main_state_time_stop_ = 0;


    // Door/window sensor state variables
    QueueHandle_t dws_event_queue_ = nullptr;
    std::atomic_bool dws_detect_isr_change_ = false;
    std::atomic_bool dws_tamper_isr_change_ = false;
    SghTimerHandle_t* dws_timer_ = nullptr;
    std::atomic_uint32_t dws_reg_read_count_ = 0;
    std::atomic_uint8_t dws_detect_state_reg_ = 0;
    std::atomic_uint8_t dws_detect_state_new_ = 0xFF;
    std::atomic_uint8_t dws_tamper_state_reg_ = 0;
    std::atomic_uint8_t dws_tamper_state_new_ = 0xFF;
    std::atomic_bool dws_read_ready_ = false;

    // VRO state variables
    QueueHandle_t vro_cmd_queue_ = nullptr;
    QueueHandle_t vro_event_queue_ = nullptr;

    std::atomic_bool vro_ready_ = true;

    t_time vro_push_state_time_ = (t_time)(-VRO_STATE_PUSH_INTERVAL);

    std::atomic<t_time> vro_operation_begin_time_ = 0;
    std::atomic<t_time> vro_operation_position_time_ = 0;
    std::atomic_int32_t vro_operation_motor_position_ = VRO_STATE_POSITION_INVALID;
    std::atomic_uint32_t vro_operation_wait_duration_ = 0;

    SghTimerHandle_t* vro_relay_timer_ = nullptr;

    std::atomic_bool vro_cmd_process_ = false;
    std::atomic_uint32_t vro_cmd_process_state_ = VRO_CMD_PROCESS_STATE_IDLE;
    std::atomic<t_time> vro_cmd_process_duration = 0;
    std::atomic_uint32_t vro_cmd_process_port_cmd_ = 0;
    std::atomic_bool vro_cmd_process_update_state_sync_ = false;
    uint32_t vro_cmd_process_port_cmd_a_mask_ = 0;
    uint32_t vro_cmd_process_port_cmd_b_mask_ = 0;

    cover::CoverOperation cover_previous_operation_ = cover::COVER_OPERATION_IDLE;
    float cover_previous_position_ = -1.0f;
    float cover_previous_tilt_ = -1.0f;
    uint8_t previous_mode_ = VRO_STATE_MODE_NONE;
    uint8_t previous_operation_ = VRO_STATE_OPERATION_INVALID;
    int32_t previous_position_ = VRO_STATE_POSITION_INVALID;
    int32_t previous_motor_position_ = VRO_STATE_POSITION_INVALID;
    int32_t previous_target_position_ = VRO_STATE_POSITION_INVALID;
};

}  // namespace esphome::supergradhermetic
