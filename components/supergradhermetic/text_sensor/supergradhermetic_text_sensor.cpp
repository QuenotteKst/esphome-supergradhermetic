#include "supergradhermetic_text_sensor.h"

namespace esphome::supergradhermetic {

static const char* const TAG = "supergradhermetic.text_sensor";

// Mode Sensor
void
SuperGradhermeticModeSensor::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticModeSensor::setup()
{
    this->parent_->register_text_sensor(this, "mode_sensor");
}

void
SuperGradhermeticModeSensor::dump_config()
{
#ifdef DEBUG_ESPHOME_TEXT_SENSOR_MODE
    ESP_LOGCONFIG(TAG, "SuperGradhermeticModeSensor");
#endif
}


// Operation Sensor
void
SuperGradhermeticOperationSensor::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticOperationSensor::setup()
{
    this->parent_->register_text_sensor(this, "operation_sensor");
}

void
SuperGradhermeticOperationSensor::dump_config()
{
#ifdef DEBUG_ESPHOME_TEXT_SENSOR_OPERATION
    ESP_LOGCONFIG(TAG, "SuperGradhermeticOperationSensor");
#endif
}


// Position Sensor
void
SuperGradhermeticPositionSensor::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticPositionSensor::setup()
{
    this->parent_->register_text_sensor(this, "position_sensor");
}

void
SuperGradhermeticPositionSensor::dump_config()
{
#ifdef DEBUG_ESPHOME_TEXT_SENSOR_POSITION
    ESP_LOGCONFIG(TAG, "SuperGradhermeticPositionSensor");
#endif
}


// Motor Position Sensor
void
SuperGradhermeticMotorPositionSensor::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticMotorPositionSensor::setup()
{
    this->parent_->register_text_sensor(this, "motor_position_sensor");
}

void
SuperGradhermeticMotorPositionSensor::dump_config()
{
#ifdef DEBUG_ESPHOME_TEXT_SENSOR_MOTOR_POSITION
    ESP_LOGCONFIG(TAG, "SuperGradhermeticMotorPositionSensor");
#endif
}


// Target Position Sensor
void
SuperGradhermeticTargetPositionSensor::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticTargetPositionSensor::setup()
{
    this->parent_->register_text_sensor(this, "target_position_sensor");
}

void
SuperGradhermeticTargetPositionSensor::dump_config()
{
#ifdef DEBUG_ESPHOME_TEXT_SENSOR_TARGET_POSITION
    ESP_LOGCONFIG(TAG, "SuperGradhermeticTargetPositionSensor");
#endif
}


}  // namespace esphome::supergradhermetic
