#pragma once
// ESP_for_hOn_PCB: conversions for the Modbus register map (shared by Modbus TCP and — in v2.0 — RTU).
#include <cmath>
#include <cstdint>
#include "esphome/components/climate/climate.h"
#include "esphome/components/haier/hon_climate.h"
#include "esphome/components/binary_sensor/binary_sensor.h"

namespace esp_for_hon_pcb {
// int16 ×10 (e.g. °C with one decimal); no value = 0x8000
inline int32_t i16x10(float v) { return std::isnan(v) ? -32768 : static_cast<int32_t>(std::lround(v * 10.0f)); }
// uint16 ×scale; no value = 0xFFFF
inline int32_t u16(float v, float scale = 1.0f) {
  return std::isnan(v) || v < 0 ? 0xFFFF : static_cast<int32_t>(std::lround(v * scale));
}
// int16; no value = 0x8000
inline int32_t i16(float v) { return std::isnan(v) ? -32768 : static_cast<int32_t>(std::lround(v)); }

// Louvres (swing): Modbus 0 off, 1 vertical, 2 horizontal, 3 both  <->  ESPHome ClimateSwingMode (OFF=0, BOTH=1, VERTICAL=2, HORIZONTAL=3)
inline int32_t swing_to_modbus(esphome::climate::ClimateSwingMode m) {
  switch (m) {
    case esphome::climate::CLIMATE_SWING_VERTICAL: return 1;
    case esphome::climate::CLIMATE_SWING_HORIZONTAL: return 2;
    case esphome::climate::CLIMATE_SWING_BOTH: return 3;
    default: return 0;
  }
}
inline esphome::climate::ClimateSwingMode swing_from_modbus(uint16_t x) {
  switch (x) {
    case 1: return esphome::climate::CLIMATE_SWING_VERTICAL;
    case 2: return esphome::climate::CLIMATE_SWING_HORIZONTAL;
    case 3: return esphome::climate::CLIMATE_SWING_BOTH;
    default: return esphome::climate::CLIMATE_SWING_OFF;
  }
}

// Preset: Modbus 0 none, 1 Turbo (BOOST), 2 Sleep (SLEEP), 3 Away (keeps ~10 °C when heating)
inline int32_t preset_to_modbus(const esphome::optional<esphome::climate::ClimatePreset> &p) {
  if (!p.has_value()) return 0;
  switch (*p) {
    case esphome::climate::CLIMATE_PRESET_BOOST: return 1;
    case esphome::climate::CLIMATE_PRESET_SLEEP: return 2;
    case esphome::climate::CLIMATE_PRESET_AWAY: return 3;
    default: return 0;
  }
}
inline esphome::climate::ClimatePreset preset_from_modbus(uint16_t x) {
  switch (x) {
    case 1: return esphome::climate::CLIMATE_PRESET_BOOST;
    case 2: return esphome::climate::CLIMATE_PRESET_SLEEP;
    case 3: return esphome::climate::CLIMATE_PRESET_AWAY;
    default: return esphome::climate::CLIMATE_PRESET_NONE;
  }
}

// Louvre positions (hOn). Modbus 0 = auto (swing on this axis), then the order of the web UI select.
using VPos = esphome::haier::hon_protocol::VerticalSwingMode;
using HPos = esphome::haier::hon_protocol::HorizontalSwingMode;
static const VPos VERTICAL_POS[] = {VPos::HEALTH_UP, VPos::MAX_UP, VPos::UP, VPos::CENTER,
                            VPos::DOWN, VPos::MAX_DOWN, VPos::HEALTH_DOWN};          // Modbus 1–7
static const HPos HORIZONTAL_POS[] = {HPos::MAX_LEFT, HPos::LEFT, HPos::CENTER, HPos::RIGHT, HPos::MAX_RIGHT};  // 1–5

inline int32_t vertical_to_modbus(const esphome::optional<VPos> &v) {
  if (!v.has_value()) return 0xFFFF;
  if (*v == VPos::AUTO || *v == VPos::AUTO_SPECIAL) return 0;
  for (int i = 0; i < 7; i++) if (VERTICAL_POS[i] == *v) return i + 1;
  return 0xFFFF;
}
inline int32_t horizontal_to_modbus(const esphome::optional<HPos> &v) {
  if (!v.has_value()) return 0xFFFF;
  if (*v == HPos::AUTO) return 0;
  for (int i = 0; i < 5; i++) if (HORIZONTAL_POS[i] == *v) return i + 1;
  return 0xFFFF;
}
// Enable swing on one axis without disabling the other (write 0 to a position register)
inline esphome::climate::ClimateSwingMode add_swing(esphome::climate::ClimateSwingMode m, bool vertical) {
  using namespace esphome::climate;
  bool v = m == CLIMATE_SWING_VERTICAL || m == CLIMATE_SWING_BOTH || vertical;
  bool h = m == CLIMATE_SWING_HORIZONTAL || m == CLIMATE_SWING_BOTH || !vertical;
  return v && h ? CLIMATE_SWING_BOTH : (v ? CLIMATE_SWING_VERTICAL : CLIMATE_SWING_HORIZONTAL);
}
inline int32_t bin(esphome::binary_sensor::BinarySensor *b) {
  return b->has_state() ? (b->state ? 1 : 0) : 0xFFFF;
}
}  // namespace esp_for_hon_pcb
