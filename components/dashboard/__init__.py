import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components.esp32 import include_builtin_idf_component
from esphome.const import CONF_ID, CONF_PASSWORD, CONF_PORT, CONF_USERNAME

DEPENDENCIES = ["network"]
ns = cg.esphome_ns.namespace("dashboard")
Dashboard = ns.class_("Dashboard", cg.Component)
CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(Dashboard),
    cv.Required(CONF_USERNAME): cv.string_strict,
    cv.Required(CONF_PASSWORD): cv.All(cv.string_strict, cv.Length(min=8)),
    cv.Optional(CONF_PORT, default=8080): cv.port,
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    include_builtin_idf_component("esp_http_server")
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.configure(config[CONF_USERNAME], config[CONF_PASSWORD], config[CONF_PORT]))
