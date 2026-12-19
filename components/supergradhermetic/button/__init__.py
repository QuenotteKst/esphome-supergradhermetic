import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import button
from .. import supergradhermetic_ns, CONF_SUPERGRADHERMETIC_ID, SuperGradhermetic


SuperGradhermeticButtonCoverReset = supergradhermetic_ns.class_("SuperGradhermeticButtonCoverReset", button.Button, cg.Component)

CONF_BUTTON_COVER_RESET = "cover_reset_button"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_SUPERGRADHERMETIC_ID): cv.use_id(SuperGradhermetic),
        cv.Optional(CONF_BUTTON_COVER_RESET): button.button_schema(
            SuperGradhermeticButtonCoverReset,
        )
    }
).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    parent = await cg.get_variable(config[CONF_SUPERGRADHERMETIC_ID])

    if conf := config.get(CONF_BUTTON_COVER_RESET):
        cover_reset_button = await button.new_button(conf)
        await cg.register_component(cover_reset_button, conf)
        cg.add(cover_reset_button.set_supergradhermetic_parent(parent))
