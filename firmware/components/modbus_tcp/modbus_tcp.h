#pragma once
// Modbus TCP server (ESP_for_hOn_PCB project). Holding register map from YAML lambdas; functions 03/04/06/16.
#include "esphome/core/component.h"
#include "esphome/components/socket/tcp_client_link.h"
#include "esphome/components/socket/tcp_listener.h"
#include <cstdint>
#include <functional>
#include <vector>

namespace esphome::modbus_tcp {

struct Register {
  uint16_t address;
  std::function<int32_t()> read;
  std::function<bool(uint16_t)> write;  // empty = read-only
};

class ModbusTcp : public Component {
 public:
  void set_port(uint16_t port) { this->link_.set_port(port); }
  void set_unit_id(uint8_t unit_id) { this->unit_id_ = unit_id; }
  void set_idle_timeout(uint32_t ms) { this->link_.set_idle_timeout(ms); }
#ifdef USE_SOCKET_IPV4_ALLOW
  void set_allow(const socket::Ipv4AllowEntry *entries, size_t count) { this->listener_.set_allow(entries, count); }
#endif
  void add_register(uint16_t address, std::function<int32_t()> read, std::function<bool(uint16_t)> write) {
    this->registers_.push_back({address, std::move(read), std::move(write)});
  }

  void setup() override;
  void loop() override;
  void dump_config() override;
  void on_shutdown() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }

 protected:
  static constexpr size_t RX_BUFFER_SIZE = 300;   // largest Modbus TCP frame: 260 B
  static constexpr uint8_t MAX_READ = 125;
  static constexpr uint8_t MAX_WRITE = 123;

  const Register *find_(uint16_t address) const;
  void read_socket_();
  void process_frames_();
  void handle_pdu_(const uint8_t *mbap, const uint8_t *pdu, size_t pdu_len);
  void reply_(const uint8_t *mbap, const uint8_t *pdu, size_t pdu_len);
  void exception_(const uint8_t *mbap, uint8_t function, uint8_t code);

  socket::TcpClientLink link_;
  socket::TcpListener listener_;
  std::vector<Register> registers_;
  uint8_t unit_id_{1};
  uint8_t rx_[RX_BUFFER_SIZE]{};
  uint16_t rx_len_{0};
  bool link_was_up_{false};
  bool rx_pending_{false};
  uint32_t requests_{0};
};

}  // namespace esphome::modbus_tcp
