#pragma once

#include "esphome/core/component.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "../supergradhermetic.h"


namespace esphome::supergradhermetic {

class SuperGradhermeticModeSensor
:
        public text_sensor::TextSensor,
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

class SuperGradhermeticOperationSensor
:
        public text_sensor::TextSensor,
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

class SuperGradhermeticPositionSensor
:
        public text_sensor::TextSensor,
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

class SuperGradhermeticMotorPositionSensor
:
        public text_sensor::TextSensor,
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


class SuperGradhermeticTargetPositionSensor
:
        public text_sensor::TextSensor,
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


}  // namespace esphome::supergradhermetic
