#include "supergradhermetic_button.h"

namespace esphome::supergradhermetic {

static const char* const TAG = "supergradhermetic.button";


// Button Reset
void
SuperGradhermeticButtonCoverReset::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticButtonCoverReset::setup()
{
    this->parent_->register_button(this, "cover_reset_button");
}

void
SuperGradhermeticButtonCoverReset::press_action()
{
#ifdef DEBUG_ESPHOME_BUTTON_COVER_RESET
    ESP_LOGD(TAG, "SuperGradhermeticButtonCoverReset::press_action() - Triggering reset action");
#endif
    this->parent_->action_cover_reset();
}


}  // namespace esphome::supergradhermetic
