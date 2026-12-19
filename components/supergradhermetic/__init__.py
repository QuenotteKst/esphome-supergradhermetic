import esphome.codegen as cg
import esphome.config_validation as cv

from esphome import pins
from esphome.const import CONF_ID


MULTI_CONF = True

# Blind specific data
CONF_OPEN_DURATION = "open_duration"
CONF_CLOSE_DURATION = "close_duration"
CONF_CLOSED_BLIND_TO_SLAT_LOW_POSITION_DURATION = "closed_blind_to_slat_low_position_duration"
CONF_CLOSED_BLIND_TO_SLAT_HIGH_POSITION_DURATION = "closed_blind_to_slat_high_position_duration"
CONF_SLAT_ORIENTATION_UNIT_DURATION = "slat_orientation_unit_duration"
CONF_SLAT_ORIENTATION_FULL_DURATION = "slat_orientation_full_duration"
# Common data
CONF_BLIND_TO_SLAT_END_WAIT_DURATION = "blind_to_slat_end_wait_duration"
CONF_MOTOR_SECURITY_DURATION = "motor_security_duration"

# Board specific data
## ISG command Relays
CONF_ISG_RELAY_A_GPIO = "isg_relay_a_gpio"
CONF_ISG_RELAY_B_GPIO = "isg_relay_b_gpio"
## Blind Buttons (Up, Down; Stop: Up+Down)
CONF_BLIND_BUTTON_UP_GPIO = "blind_button_up_gpio"
CONF_BLIND_BUTTON_DOWN_GPIO = "blind_button_down_gpio"
## Door/Window sensor
CONF_DOOR_WINDOW_SENSOR_DETECT_GPIO = "door_window_sensor_detect_gpio"
CONF_DOOR_WINDOW_SENSOR_TAMPER_GPIO = "door_window_sensor_tamper_gpio"



# C++ namespace
supergradhermetic_ns = cg.esphome_ns.namespace("supergradhermetic")
SuperGradhermetic = supergradhermetic_ns.class_("SuperGradhermetic", cg.Component)

CONF_SUPERGRADHERMETIC_ID = "supergradhermetic_id"

# The configuration schema to validate the user config against
CONFIG_SCHEMA = cv.COMPONENT_SCHEMA.extend(
    {
        cv.GenerateID(): cv.declare_id(SuperGradhermetic),
        cv.Required(CONF_OPEN_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_CLOSE_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_CLOSED_BLIND_TO_SLAT_LOW_POSITION_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_CLOSED_BLIND_TO_SLAT_HIGH_POSITION_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_SLAT_ORIENTATION_UNIT_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_SLAT_ORIENTATION_FULL_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_BLIND_TO_SLAT_END_WAIT_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_MOTOR_SECURITY_DURATION): cv.positive_time_period_milliseconds,
        cv.Required(CONF_ISG_RELAY_A_GPIO): pins.gpio_output_pin_schema,
        cv.Required(CONF_ISG_RELAY_B_GPIO): pins.gpio_output_pin_schema,
        cv.Optional(CONF_BLIND_BUTTON_UP_GPIO): pins.gpio_input_pin_schema,
        cv.Optional(CONF_BLIND_BUTTON_DOWN_GPIO): pins.gpio_input_pin_schema,
        cv.Optional(CONF_DOOR_WINDOW_SENSOR_DETECT_GPIO): pins.gpio_input_pin_schema,
        cv.Optional(CONF_DOOR_WINDOW_SENSOR_TAMPER_GPIO): pins.gpio_input_pin_schema,
    }
)


async def to_code(config):
    isg_relay_a_gpio = await cg.gpio_pin_expression(config[CONF_ISG_RELAY_A_GPIO])
    isg_relay_b_gpio = await cg.gpio_pin_expression(config[CONF_ISG_RELAY_B_GPIO])

    # Declare new component
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    # Configure the component
    cg.add(var.set_blind_configuration(
            config[CONF_OPEN_DURATION],
            config[CONF_CLOSE_DURATION],
            config[CONF_CLOSED_BLIND_TO_SLAT_LOW_POSITION_DURATION],
            config[CONF_CLOSED_BLIND_TO_SLAT_HIGH_POSITION_DURATION],
            config[CONF_SLAT_ORIENTATION_UNIT_DURATION],
            config[CONF_SLAT_ORIENTATION_FULL_DURATION],
            config[CONF_BLIND_TO_SLAT_END_WAIT_DURATION],
            config[CONF_MOTOR_SECURITY_DURATION]))
    cg.add(var.set_isg_relays_gpio(
            isg_relay_a_gpio,
            isg_relay_b_gpio))

    if CONF_BLIND_BUTTON_UP_GPIO in config and CONF_BLIND_BUTTON_DOWN_GPIO in config:
        blind_button_up_gpio = await cg.gpio_pin_expression(config[CONF_BLIND_BUTTON_UP_GPIO])
        blind_button_down_gpio = await cg.gpio_pin_expression(config[CONF_BLIND_BUTTON_DOWN_GPIO])
        cg.add(var.set_blind_buttons_gpio(
                blind_button_up_gpio,
                blind_button_down_gpio))

    if CONF_DOOR_WINDOW_SENSOR_DETECT_GPIO in config:
        door_window_sensor_detect_gpio = await cg.gpio_pin_expression(config[CONF_DOOR_WINDOW_SENSOR_DETECT_GPIO])
        cg.add(var.set_door_window_sensor_detect_gpio(door_window_sensor_detect_gpio))

    if CONF_DOOR_WINDOW_SENSOR_TAMPER_GPIO in config:
        door_window_sensor_tamper_gpio = await cg.gpio_pin_expression(config[CONF_DOOR_WINDOW_SENSOR_TAMPER_GPIO])
        cg.add(var.set_door_window_sensor_tamper_gpio(door_window_sensor_tamper_gpio))
