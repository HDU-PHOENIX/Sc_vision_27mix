#include "../include/serial.hpp"

#include <cstring>

namespace serial_phoenix
{
SerialCode Serial::open(std::string port, std::shared_ptr<SPconfig> config, size_t bytes_)
{
  if (this->is_open()) {
    return SerialCode::Value::OPEN_OPENED;
  }
  if (std::filesystem::exists(port) == false) {
    return SerialCode::Value::OPEN_DEV_NOT_EXIST;
  }

  this->bytes_ = bytes_;
  this->read_buffer_.resize(this->bytes_);
  this->write_buffer_.resize(this->bytes_);

  try {
    this->serial_ = std::make_unique<serial::Serial>();
    this->serial_->setPort(port);
    this->serial_->setBaudrate(config ? config->baud_rate : 115200);
    this->serial_->setFlowcontrol(serial::flowcontrol_none);
    this->serial_->setParity(serial::parity_none);
    this->serial_->setStopbits(serial::stopbits_one);
    this->serial_->setBytesize(serial::eightbits);
    serial::Timeout timeout = serial::Timeout::simpleTimeout(1000);
    this->serial_->setTimeout(timeout);
    this->serial_->open();
  } catch (const std::exception &) {
    this->serial_.reset();
    return SerialCode::Value::OPEN_FAIL;
  }

  return this->serial_->isOpen() ? SerialCode::Value::OK : SerialCode::Value::OPEN_FAIL;
}

bool Serial::is_open() const
{
  return this->serial_ && this->serial_->isOpen();
}

bool Serial::SetByte(size_t bytes)
{
  if (!this->is_open()) {
    return false;
  }
  this->bytes_ = bytes;
  return true;
}

SerialCode Serial::close()
{
  if (!this->is_open()) {
    return SerialCode::Value::CLOSE_NOT_OPENED;
  }
  try {
    this->serial_->close();
  } catch (const std::exception &) {
    return SerialCode::Value::CLOSE_FAIL;
  }
  this->serial_.reset();
  this->bytes_ = 0;
  return SerialCode::Value::OK;
}
}  // namespace serial_phoenix
