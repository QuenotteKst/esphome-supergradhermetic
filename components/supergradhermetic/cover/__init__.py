from esphome.components import cover
import esphome.config_validation as cv
import esphome.codegen as cg
from .. import supergradhermetic_ns, CONF_SUPERGRADHERMETIC_ID, SuperGradhermetic
from esphome.const import CONF_ID


DEPENDENCIES = ["supergradhermetic"]

SuperGradhermeticCover = supergradhermetic_ns.class_("SuperGradhermeticCover", cover.Cover, cg.Component)

CONFIG_SCHEMA = cv.All(
  cover.cover_schema(SuperGradhermeticCover).extend({
    cv.GenerateID(): cv.declare_id(SuperGradhermeticCover),
    cv.GenerateID(CONF_SUPERGRADHERMETIC_ID): cv.use_id(SuperGradhermetic),
  }),
)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await cover.register_cover(var, config)
    parent = await cg.get_variable(config[CONF_SUPERGRADHERMETIC_ID])
    cg.add(var.set_supergradhermetic_parent(parent))
