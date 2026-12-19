#include "supergradhermetic_binary_sensor.h"

namespace esphome::supergradhermetic {

static const char* const TAG = "supergradhermetic.binary_sensor";


// Door Window Sensor
void
SuperGradhermeticDoorWindowSensor::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticDoorWindowSensor::setup()
{
    this->parent_->register_binary_sensor(this, "door_window_sensor");
}

void
SuperGradhermeticDoorWindowSensor::dump_config()
{
#ifdef DEBUG_ESPHOME_BINARY_SENSOR_DWS_DETECT
    ESP_LOGCONFIG(TAG, "SuperGradhermeticDoorWindowSensor");
#endif
}


// Door Window Sensor Tamper
void
SuperGradhermeticDoorWindowSensorTamper::set_supergradhermetic_parent(
        SuperGradhermetic* parent)
{
    this->parent_ = parent;
}

void
SuperGradhermeticDoorWindowSensorTamper::setup()
{
    this->parent_->register_binary_sensor(this, "door_window_sensor_tamper");
}

void
SuperGradhermeticDoorWindowSensorTamper::dump_config()
{
#ifdef DEBUG_ESPHOME_BINARY_SENSOR_DWS_TAMPER
    ESP_LOGCONFIG(TAG, "SuperGradhermeticDoorWindowSensorTamper");
#endif
}


}  // namespace esphome::supergradhermetic
