#pragma once

#include "esphome/core/component.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "../supergradhermetic.h"


namespace esphome::supergradhermetic {


class SuperGradhermeticDoorWindowSensor
:
        public binary_sensor::BinarySensor,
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
    dump_config()
    override;


protected:
    SuperGradhermetic* parent_;
};


class SuperGradhermeticDoorWindowSensorTamper
:
        public binary_sensor::BinarySensor,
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
    dump_config()
    override;


protected:
    SuperGradhermetic* parent_ = nullptr;
};

}  // namespace esphome::supergradhermetic
