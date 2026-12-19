#pragma once

#include "esphome/core/component.h"
#include "esphome/components/cover/cover.h"
#include "../supergradhermetic.h"

namespace esphome::supergradhermetic {

class SuperGradhermeticCover
:
        public cover::Cover,
        public Component
{
public:
    void
    set_supergradhermetic_parent(
            SuperGradhermetic *parent);

    void
    save_board_vro_state(
            uint8_t mode,
            uint8_t operation,
            int32_t position,
            int32_t motor_position,
            int32_t target_position,
            bool sync);

    void
    update_state(
        cover::CoverOperation current_operation,
        float position,
        float tilt);


public:
    void
    setup()
    override;

    void
    dump_config()
    override;

    void
    control(
            const cover::CoverCall &call)
    override;

    cover::CoverTraits
    get_traits()
    override;


protected:
    SuperGradhermetic* parent_ = nullptr;
    ESPPreferenceObject vro_pref_mode_;
    ESPPreferenceObject vro_pref_operation_;
    ESPPreferenceObject vro_pref_position_;
    ESPPreferenceObject vro_pref_motor_position_;
    ESPPreferenceObject vro_pref_target_position_;
};

}  // namespace esphome::supergradhermetic
