#pragma once

#include "esphome/core/component.h"
#include "esphome/components/button/button.h"
#include "../supergradhermetic.h"

namespace esphome::supergradhermetic {

class SuperGradhermeticButtonCoverReset
:
        public button::Button,
        public Component
{
public:
    void
    set_supergradhermetic_parent(
            SuperGradhermetic* parent);


public:
    void
    setup()
    override;

    void
    press_action()
    override;


protected:
    SuperGradhermetic* parent_;
};

}  // namespace esphome::supergradhermetic
