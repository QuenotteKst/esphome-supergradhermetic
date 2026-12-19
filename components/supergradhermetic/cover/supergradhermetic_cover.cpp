#include "supergradhermetic_cover.h"


namespace esphome::supergradhermetic {

static const char* const TAG = "supergradhermetic.cover";

// Random 32bit value; If this changes existing restore preferences are invalidated
static const uint32_t PREF_MODE_KEY = 0x8BD034BAUL;
static const uint32_t PREF_OPERATION_KEY = 0x8BD034C4UL;
static const uint32_t PREF_POSITION_KEY = 0x8BD034CEUL;
static const uint32_t PREF_MOTOR_POSITION_KEY = 0x8BD034D8UL;
static const uint32_t PREF_TARGET_POSITION_KEY = 0x8BD034E2UL;

void
SuperGradhermeticCover::set_supergradhermetic_parent(
        SuperGradhermetic *parent)
{
    this->parent_ = parent;
}

void SuperGradhermeticCover::setup()
{
    this->parent_->register_cover(this);
    bool restored = false;

    this->vro_pref_mode_ = global_preferences->make_preference<SuperGradhermeticVroPrefMode>(PREF_MODE_KEY);
    this->vro_pref_operation_ = global_preferences->make_preference<SuperGradhermeticVroPrefOperation>(PREF_OPERATION_KEY);
    this->vro_pref_position_ = global_preferences->make_preference<SuperGradhermeticVroPrefPosition>(PREF_POSITION_KEY);
    this->vro_pref_motor_position_ = global_preferences->make_preference<SuperGradhermeticVroPrefMotorPosition>(PREF_MOTOR_POSITION_KEY);
    this->vro_pref_target_position_ = global_preferences->make_preference<SuperGradhermeticVroPrefTargetPosition>(PREF_TARGET_POSITION_KEY);

    // Load the saved state from preferences
    SuperGradhermeticVroState recoveredState{};

    SuperGradhermeticVroPrefMode recoveredMode{};
    if (this->vro_pref_mode_.load(&recoveredMode)) {
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGD(TAG, "Vro State Mode loaded from preferences");
#endif
        recoveredState.mode = recoveredMode.mode;
        restored = true;
    }
    SuperGradhermeticVroPrefOperation recoveredOperation{};
    if (this->vro_pref_operation_.load(&recoveredOperation)) {
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGD(TAG, "Vro State Operation loaded from preferences");
#endif
        recoveredState.operation = recoveredOperation.operation;
        restored = true;
    }
    SuperGradhermeticVroPrefPosition recoveredPosition{};
    if (this->vro_pref_position_.load(&recoveredPosition)) {
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGD(TAG, "Vro State Position loaded from preferences");
#endif
        recoveredState.position = recoveredPosition.position;
        restored = true;
    }
    SuperGradhermeticVroPrefMotorPosition recoveredMotorPosition{};
    if (this->vro_pref_motor_position_.load(&recoveredMotorPosition)) {
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGD(TAG, "Vro State Motor Position loaded from preferences");
#endif
        recoveredState.motor_position = recoveredMotorPosition.motor_position;
        restored = true;
    }
    SuperGradhermeticVroPrefTargetPosition recoveredTargetPosition{};
    if (this->vro_pref_target_position_.load(&recoveredTargetPosition)) {
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGD(TAG, "Vro State Target Position loaded from preferences");
#endif
        recoveredState.target_position = recoveredTargetPosition.target_position;
        restored = true;
    }

    if (restored) {
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGD(TAG, "Vro State loaded to board state");
#endif
        this->parent_->load_board_vro_state(recoveredState);
    }
}

void
SuperGradhermeticCover::dump_config()
{
#ifdef DEBUG_ESPHOME_COVER
    ESP_LOGCONFIG(TAG, "SuperGradhermeticCover");
#endif
}

void
SuperGradhermeticCover::save_board_vro_state(
        uint8_t mode,
        uint8_t operation,
        int32_t position,
        int32_t motor_position,
        int32_t target_position,
        bool sync)
{
#ifdef DEBUG_ESPHOME_COVER
    ESP_LOGD(TAG, "Vro State saved to preferences: Mode:%02x, Operation:%02x, Position:%ld, MotorPosition:%ld, TargetPosition:%ld, Sync:%d",
            mode,
            operation,
            position,
            motor_position,
            target_position,
            sync);
#endif
    SuperGradhermeticVroPrefMode recoveredMode{ .mode = mode };
    this->vro_pref_mode_.save(&recoveredMode);
    SuperGradhermeticVroPrefOperation recoveredOperation{ .operation = operation };
    this->vro_pref_operation_.save(&recoveredOperation);
    SuperGradhermeticVroPrefPosition recoveredPosition{ .position = position };
    this->vro_pref_position_.save(&recoveredPosition);
    SuperGradhermeticVroPrefMotorPosition recoveredMotorPosition{ .motor_position = motor_position };
    this->vro_pref_motor_position_.save(&recoveredMotorPosition);
    SuperGradhermeticVroPrefTargetPosition recoveredTargetPosition{ .target_position = target_position };
    this->vro_pref_target_position_.save(&recoveredTargetPosition);
    if (sync) {
        global_preferences->sync();
    }
}

cover::CoverTraits
SuperGradhermeticCover::get_traits()
{
    auto traits = cover::CoverTraits();
    traits.set_is_assumed_state(false);
    traits.set_supports_position(true);
    traits.set_supports_stop(true);
    traits.set_supports_tilt(true);
    traits.set_supports_toggle(false);
    return traits;
}

void
SuperGradhermeticCover::control(
        const cover::CoverCall& call)
{
    if (call.get_stop()) {
        // Stop the cover
        this->parent_->action_cover_stop();
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGI(TAG, "Stopping the cover");
#endif
    }
    // else if (call.get_toggle()) {
    //     this->parent_->action_cover_toggle();
    // }
    else if (call.get_tilt().has_value()) {
        int tiltPosition = (int)(*call.get_tilt() * BROKER_VRO_POSITION_OPEN);
        int tiltPositionRanged = ((tiltPosition + BROKER_VRO_POSITION_HALF_STEP) / BROKER_VRO_POSITION_STEP) * BROKER_VRO_POSITION_STEP * BROKER_VRO_POSITION_FACTOR;
        // Ensure the result is within valid bounds [VRO_STATE_POSITION_CLOSE, VRO_STATE_POSITION_OPEN]
        tiltPositionRanged = clamp(tiltPositionRanged, (int)(VRO_STATE_POSITION_CLOSE), (int)(VRO_STATE_POSITION_OPEN));
        // Tilt the cover
#ifdef DEBUG_ESPHOME_COVER
        ESP_LOGI(TAG, "Tilting the cover: %d", tiltPositionRanged);
#endif
        this->parent_->action_cover_orientation(tiltPositionRanged);
    }
    else if (call.get_position().has_value()) {
        int position = (int)(*call.get_position() * BROKER_VRO_POSITION_OPEN);
        if (position == BROKER_VRO_POSITION_CLOSE) {
            // Close the cover
#ifdef DEBUG_ESPHOME_COVER
            ESP_LOGI(TAG, "Closing the cover");
#endif
            this->parent_->action_cover_close();
        } else if (position == BROKER_VRO_POSITION_OPEN) {
            // Open the cover
#ifdef DEBUG_ESPHOME_COVER
            ESP_LOGI(TAG, "Opening the cover");
#endif
            this->parent_->action_cover_open();
        } else {
            int positionRanged = ((position + BROKER_VRO_POSITION_HALF_STEP) / BROKER_VRO_POSITION_STEP) * BROKER_VRO_POSITION_STEP * BROKER_VRO_POSITION_FACTOR;
            // Ensure the result is within valid bounds [VRO_STATE_POSITION_CLOSE, VRO_STATE_POSITION_OPEN]
            positionRanged = clamp(positionRanged, (int)(VRO_STATE_POSITION_CLOSE), (int)(VRO_STATE_POSITION_OPEN));
            // Move the cover to the specified position
#ifdef DEBUG_ESPHOME_COVER
            ESP_LOGI(TAG, "Moving the cover to position: %d", positionRanged);
#endif
            this->parent_->action_cover_position(positionRanged);
        }
    }
}

void
SuperGradhermeticCover::update_state(
        cover::CoverOperation current_operation,
        float position,
        float tilt)
{
    this->current_operation = current_operation;
    this->position = position;
    this->tilt = tilt;

#ifdef DEBUG_ESPHOME_COVER
    ESP_LOGV(TAG, "SuperGradhermeticCover::update_state() - operation is %d", this->current_operation);
    ESP_LOGV(TAG, "SuperGradhermeticCover::update_state() - position is %f", this->position);
    ESP_LOGV(TAG, "SuperGradhermeticCover::update_state() - tilt is %f", this->tilt);
    ESP_LOGD(TAG, "SuperGradhermeticCover::update_state() - state changed");
#endif

    this->publish_state();
}

}  // namespace esphome::supergradhermetic
