from esphome.components import text_sensor
import esphome.config_validation as cv
import esphome.codegen as cg
from .. import supergradhermetic_ns, CONF_SUPERGRADHERMETIC_ID, SuperGradhermetic


DEPENDENCIES = ["supergradhermetic"]

SuperGradhermeticModeSensor = supergradhermetic_ns.class_("SuperGradhermeticModeSensor", text_sensor.TextSensor, cg.Component)
SuperGradhermeticOperationSensor = supergradhermetic_ns.class_("SuperGradhermeticOperationSensor", text_sensor.TextSensor, cg.Component)
SuperGradhermeticPositionSensor = supergradhermetic_ns.class_("SuperGradhermeticPositionSensor", text_sensor.TextSensor, cg.Component)
SuperGradhermeticMotorPositionSensor = supergradhermetic_ns.class_("SuperGradhermeticMotorPositionSensor", text_sensor.TextSensor, cg.Component)
SuperGradhermeticTargetPositionSensor = supergradhermetic_ns.class_("SuperGradhermeticTargetPositionSensor", text_sensor.TextSensor, cg.Component)


CONF_MODE_SENSOR = "mode_sensor"
CONF_OPERATION_SENSOR = "operation_sensor"
CONF_POSITION_SENSOR = "position_sensor"
CONF_MOTOR_POSITION_SENSOR = "motor_position_sensor"
CONF_TARGET_POSITION_SENSOR = "target_position_sensor"


CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_SUPERGRADHERMETIC_ID): cv.use_id(SuperGradhermetic),
        cv.Optional(CONF_MODE_SENSOR): text_sensor.text_sensor_schema(
            SuperGradhermeticModeSensor
        ).add_extra(cv.requires_component("supergradhermetic")),
        cv.Optional(CONF_OPERATION_SENSOR): text_sensor.text_sensor_schema(
            SuperGradhermeticOperationSensor
        ).add_extra(cv.requires_component("supergradhermetic")),
        cv.Optional(CONF_POSITION_SENSOR): text_sensor.text_sensor_schema(
            SuperGradhermeticPositionSensor
        ).add_extra(cv.requires_component("supergradhermetic")),
        cv.Optional(CONF_MOTOR_POSITION_SENSOR): text_sensor.text_sensor_schema(
            SuperGradhermeticMotorPositionSensor
        ).add_extra(cv.requires_component("supergradhermetic")),
        cv.Optional(CONF_TARGET_POSITION_SENSOR): text_sensor.text_sensor_schema(
            SuperGradhermeticTargetPositionSensor
        ).add_extra(cv.requires_component("supergradhermetic")),
    }
)

async def to_code(config):
    parent = await cg.get_variable(config[CONF_SUPERGRADHERMETIC_ID])

    if conf := config.get(CONF_MODE_SENSOR):
        mode_sensor = await text_sensor.new_text_sensor(conf)
        await cg.register_component(mode_sensor, conf)
        cg.add(mode_sensor.set_supergradhermetic_parent(parent))

    if conf := config.get(CONF_OPERATION_SENSOR):
        operation_sensor = await text_sensor.new_text_sensor(conf)
        await cg.register_component(operation_sensor, conf)
        cg.add(operation_sensor.set_supergradhermetic_parent(parent))

    if conf := config.get(CONF_POSITION_SENSOR):
        position_sensor = await text_sensor.new_text_sensor(conf)
        await cg.register_component(position_sensor, conf)
        cg.add(position_sensor.set_supergradhermetic_parent(parent))

    if conf := config.get(CONF_MOTOR_POSITION_SENSOR):
        motor_position_sensor = await text_sensor.new_text_sensor(conf)
        await cg.register_component(motor_position_sensor, conf)
        cg.add(motor_position_sensor.set_supergradhermetic_parent(parent))

    if conf := config.get(CONF_TARGET_POSITION_SENSOR):
        target_position_sensor = await text_sensor.new_text_sensor(conf)
        await cg.register_component(target_position_sensor, conf)
        cg.add(target_position_sensor.set_supergradhermetic_parent(parent))
