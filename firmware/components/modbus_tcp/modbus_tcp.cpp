#include "modbus_tcp.h"
#include "esphome/core/log.h"
#include <cinttypes>
#include <cstring>

namespace esphome::modbus_tcp {

static const char *const TAG = "modbus_tcp";

// Modbus exception codes
static constexpr uint8_t EX_ILLEGAL_FUNCTION = 0x01;
static constexpr uint8_t EX_ILLEGAL_ADDRESS = 0x02;
static constexpr uint8_t EX_ILLEGAL_VALUE = 0x03;
static constexpr uint8_t EX_DEVICE_FAILURE = 0x04;

static inline uint16_t be16(const uint8_t *p) { return static_cast<uint16_t>((p[0] << 8) | p[1]); }
static inline void put16(uint8_t *p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v >> 8);
  p[1] = static_cast<uint8_t>(v & 0xFF);
}

void ModbusTcp::setup() {
  this->link_.begin(TAG);
  this->listener_.begin(TAG);
}

void ModbusTcp::dump_config() {
  ESP_LOGCONFIG(TAG,
                "Modbus TCP:\n"
                "  Port: %u\n"
                "  Unit ID: %u\n"
                "  Registers: %u\n"
                "  Idle timeout: %" PRIu32 " ms",
                this->link_.port(), this->unit_id_, static_cast<unsigned>(this->registers_.size()),
                this->link_.idle_timeout());
  this->listener_.dump_config();
}

void ModbusTcp::on_shutdown() {
  this->link_.close();
  this->listener_.close();
}

const Register *ModbusTcp::find_(uint16_t address) const {
  for (const auto &r : this->registers_) {
    if (r.address == address)
      return &r;
  }
  return nullptr;
}

void ModbusTcp::loop() {
  this->listener_.poll(this->link_, !this->link_was_up_);
  bool up = this->link_.connected();
  if (up != this->link_was_up_) {
    this->link_was_up_ = up;
    this->rx_len_ = 0;
    this->rx_pending_ = false;
    ESP_LOGD(TAG, up ? "Client connected" : "Client disconnected");
  }
  if (!up)
    return;
  if (this->rx_pending_ || this->link_.ready()) {
    this->read_socket_();
    this->process_frames_();
  }
  this->link_.check_idle();
  this->link_.flush_tx();
}

void ModbusTcp::read_socket_() {
  size_t room = RX_BUFFER_SIZE - this->rx_len_;
  if (room == 0) {
    // frame does not fit the buffer — garbage; start over
    this->rx_len_ = 0;
    room = RX_BUFFER_SIZE;
  }
  ssize_t count = this->link_.read(this->rx_ + this->rx_len_, room);
  if (count <= 0) {
    if (count == 0)
      this->rx_pending_ = false;
    return;
  }
  this->link_.note_io();
  this->rx_len_ += static_cast<uint16_t>(count);
  this->rx_pending_ = static_cast<size_t>(count) == room;
}

void ModbusTcp::process_frames_() {
  // MBAP: transaction(2) protocol(2) length(2) unit(1), then PDU (length-1 bytes)
  while (this->rx_len_ >= 8) {
    uint16_t protocol = be16(this->rx_ + 2);
    uint16_t length = be16(this->rx_ + 4);
    if (protocol != 0 || length < 2 || length > 254) {
      ESP_LOGW(TAG, "Invalid MBAP header (protocol %u, length %u) — buffer cleared", protocol, length);
      this->rx_len_ = 0;
      return;
    }
    size_t total = 6u + length;
    if (this->rx_len_ < total)
      return;  // wait for the rest of the frame
    this->handle_pdu_(this->rx_, this->rx_ + 7, length - 1u);
    std::memmove(this->rx_, this->rx_ + total, this->rx_len_ - total);
    this->rx_len_ -= static_cast<uint16_t>(total);
  }
}

void ModbusTcp::reply_(const uint8_t *mbap, const uint8_t *pdu, size_t pdu_len) {
  uint8_t out[7 + 1 + 2 * MAX_READ + 1];
  std::memcpy(out, mbap, 4);  // transaction + protocol
  put16(out + 4, static_cast<uint16_t>(pdu_len + 1));
  out[6] = mbap[6];
  std::memcpy(out + 7, pdu, pdu_len);
  size_t len = 7 + pdu_len;
  if (this->link_.queue(out, len) < len)
    ESP_LOGW(TAG, "Transmit buffer full — response lost");
}

void ModbusTcp::exception_(const uint8_t *mbap, uint8_t function, uint8_t code) {
  uint8_t pdu[2] = {static_cast<uint8_t>(function | 0x80), code};
  ESP_LOGD(TAG, "Exception %u for function %u", code, function);
  this->reply_(mbap, pdu, 2);
}

void ModbusTcp::handle_pdu_(const uint8_t *mbap, const uint8_t *pdu, size_t pdu_len) {
  this->requests_++;
  uint8_t unit = mbap[6];
  uint8_t fn = pdu[0];
  // Answer our own unit ID and also 0 and 255 (commonly used with Modbus TCP).
  if (unit != this->unit_id_ && unit != 0 && unit != 255) {
    ESP_LOGV(TAG, "Skipped frame for unit %u", unit);
    return;
  }
  switch (fn) {
    case 0x03:
    case 0x04: {
      if (pdu_len != 5)
        return this->exception_(mbap, fn, EX_ILLEGAL_VALUE);
      uint16_t start = be16(pdu + 1), qty = be16(pdu + 3);
      if (qty < 1 || qty > MAX_READ)
        return this->exception_(mbap, fn, EX_ILLEGAL_VALUE);
      if (static_cast<uint32_t>(start) + qty > 0x10000u)
        return this->exception_(mbap, fn, EX_ILLEGAL_ADDRESS);
      uint8_t resp[2 + 2 * MAX_READ];
      resp[0] = fn;
      resp[1] = static_cast<uint8_t>(2 * qty);
      for (uint16_t i = 0; i < qty; i++) {
        const Register *r = this->find_(static_cast<uint16_t>(start + i));
        if (r == nullptr)
          return this->exception_(mbap, fn, EX_ILLEGAL_ADDRESS);
        put16(resp + 2 + 2 * i, static_cast<uint16_t>(r->read() & 0xFFFF));
      }
      return this->reply_(mbap, resp, 2 + 2 * qty);
    }
    case 0x06: {
      if (pdu_len != 5)
        return this->exception_(mbap, fn, EX_ILLEGAL_VALUE);
      uint16_t addr = be16(pdu + 1), value = be16(pdu + 3);
      const Register *r = this->find_(addr);
      if (r == nullptr || !r->write)
        return this->exception_(mbap, fn, EX_ILLEGAL_ADDRESS);
      if (!r->write(value))
        return this->exception_(mbap, fn, EX_ILLEGAL_VALUE);
      ESP_LOGD(TAG, "Write register %u = %u", addr, value);
      return this->reply_(mbap, pdu, 5);  // response = echo of the request
    }
    case 0x10: {
      if (pdu_len < 6)
        return this->exception_(mbap, fn, EX_ILLEGAL_VALUE);
      uint16_t start = be16(pdu + 1), qty = be16(pdu + 3);
      uint8_t bytes = pdu[5];
      if (qty < 1 || qty > MAX_WRITE || bytes != 2 * qty || pdu_len != 6u + bytes)
        return this->exception_(mbap, fn, EX_ILLEGAL_VALUE);
      // check all addresses first, then write (all or nothing as far as addresses go)
      for (uint16_t i = 0; i < qty; i++) {
        const Register *r = this->find_(static_cast<uint16_t>(start + i));
        if (r == nullptr || !r->write)
          return this->exception_(mbap, fn, EX_ILLEGAL_ADDRESS);
      }
      for (uint16_t i = 0; i < qty; i++) {
        const Register *r = this->find_(static_cast<uint16_t>(start + i));
        if (!r->write(be16(pdu + 6 + 2 * i)))
          return this->exception_(mbap, fn, i == 0 ? EX_ILLEGAL_VALUE : EX_DEVICE_FAILURE);
      }
      ESP_LOGD(TAG, "Write %u registers from %u", qty, start);
      uint8_t resp[5] = {fn, pdu[1], pdu[2], pdu[3], pdu[4]};
      return this->reply_(mbap, resp, 5);
    }
    default:
      return this->exception_(mbap, fn, EX_ILLEGAL_FUNCTION);
  }
}

}  // namespace esphome::modbus_tcp
