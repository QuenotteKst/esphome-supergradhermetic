from esphome.components import binary_sensor
import esphome.config_validation as cv
import esphome.codegen as cg
from .. import supergradhermetic_ns, CONF_SUPERGRADHERMETIC_ID, SuperGradhermetic


DEPENDENCIES = ["supergradhermetic"]

SuperGradhermeticDoorWindowSensor = supergradhermetic_ns.class_("SuperGradhermeticDoorWindowSensor", binary_sensor.BinarySensor, cg.Component)
SuperGradhermeticDoorWindowSensorTamper = supergradhermetic_ns.class_("SuperGradhermeticDoorWindowSensorTamper", binary_sensor.BinarySensor, cg.Component)


CONF_DOOR_WINDOW_SENSOR = "door_window_sensor"
CONF_DOOR_WINDOW_SENSOR_TAMPER = "door_window_sensor_tamper"


CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_SUPERGRADHERMETIC_ID): cv.use_id(SuperGradhermetic),
        cv.Optional(CONF_DOOR_WINDOW_SENSOR): binary_sensor.binary_sensor_schema(
            SuperGradhermeticDoorWindowSensor
        ).add_extra(cv.requires_component("supergradhermetic")),

        cv.Optional(CONF_DOOR_WINDOW_SENSOR_TAMPER): binary_sensor.binary_sensor_schema(
            SuperGradhermeticDoorWindowSensorTamper
        ).add_extra(cv.requires_component("supergradhermetic"))
    }
)

async def to_code(config):
    parent = await cg.get_variable(config[CONF_SUPERGRADHERMETIC_ID])

    if conf := config.get(CONF_DOOR_WINDOW_SENSOR):
        door_window_sensor = await binary_sensor.new_binary_sensor(conf)
        await cg.register_component(door_window_sensor, conf)
        cg.add(door_window_sensor.set_supergradhermetic_parent(parent))

    if conf := config.get(CONF_DOOR_WINDOW_SENSOR_TAMPER):
        door_window_sensor_tamper = await binary_sensor.new_binary_sensor(conf)
        await cg.register_component(door_window_sensor_tamper, conf)
        cg.add(door_window_sensor_tamper.set_supergradhermetic_parent(parent))
