"""Modbus TCP server for ESPHome (ESP_for_hOn_PCB project). Holding registers are defined in YAML with lambdas.

Functions: 03 and 04 (read, shared map), 06 (write single), 16 (write multiple). One client at a time
(like tcp_uart), list of allowed IP addresses, disconnect after inactivity.
"""
import esphome.codegen as cg
from esphome.components import network, socket
from esphome.components.const import CONF_ALLOWED_IPS
import esphome.config_validation as cv
from esphome.const import CONF_ADDRESS, CONF_ID, CONF_PORT

DEPENDENCIES = ["network"]
AUTO_LOAD = ["socket"]

CONF_UNIT_ID = "unit_id"
CONF_REGISTERS = "registers"
CONF_READ_LAMBDA = "read_lambda"
CONF_WRITE_LAMBDA = "write_lambda"
CONF_IDLE_TIMEOUT = "idle_timeout"

modbus_tcp_ns = cg.esphome_ns.namespace("modbus_tcp")
ModbusTcp = modbus_tcp_ns.class_("ModbusTcp", cg.Component)

REGISTER_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_ADDRESS): cv.uint16_t,
        cv.Required(CONF_READ_LAMBDA): cv.returning_lambda,
        cv.Optional(CONF_WRITE_LAMBDA): cv.returning_lambda,
    }
)


def _unique_addresses(config):
    seen = set()
    for reg in config[CONF_REGISTERS]:
        if reg[CONF_ADDRESS] in seen:
            raise cv.Invalid(f"Register {reg[CONF_ADDRESS]} defined twice")
        seen.add(reg[CONF_ADDRESS])
    return config


def _sockets(config):
    network.require_ipv4("modbus_tcp")(config)
    socket.consume_sockets(1, "modbus_tcp", socket.SocketType.TCP_LISTEN)(config)
    return socket.consume_sockets(1, "modbus_tcp")(config)


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(ModbusTcp),
            cv.Optional(CONF_PORT, default=502): cv.port,
            cv.Optional(CONF_UNIT_ID, default=1): cv.int_range(min=0, max=255),
            cv.Optional(CONF_ALLOWED_IPS): socket.IPV4_ALLOW_SCHEMA,
            cv.Optional(CONF_IDLE_TIMEOUT, default="60s"): cv.positive_time_period_milliseconds,
            cv.Required(CONF_REGISTERS): cv.All(cv.ensure_list(REGISTER_SCHEMA), cv.Length(min=1)),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _unique_addresses,
    _sockets,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    socket.require_tcp_listener()
    socket.add_ipv4_allow(var.set_allow, config.get(CONF_ALLOWED_IPS), config[CONF_ID])
    cg.add(var.set_port(config[CONF_PORT]))
    cg.add(var.set_unit_id(config[CONF_UNIT_ID]))
    cg.add(var.set_idle_timeout(config[CONF_IDLE_TIMEOUT]))
    for reg in config[CONF_REGISTERS]:
        read = await cg.process_lambda(reg[CONF_READ_LAMBDA], [], return_type=cg.int32)
        if CONF_WRITE_LAMBDA in reg:
            write = await cg.process_lambda(
                reg[CONF_WRITE_LAMBDA], [(cg.uint16, "x")], return_type=cg.bool_
            )
        else:
            write = cg.RawExpression("nullptr")
        cg.add(var.add_register(reg[CONF_ADDRESS], read, write))
