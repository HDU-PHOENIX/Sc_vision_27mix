template <>
inline SerialCode Serial::read_unsafe(std::vector<uint8_t> & out)
{
  if (!this->is_open()) {
    return SerialCode::Value::READ_NOT_OPENED;
  }
  try {
    this->read_buffer_.resize(out.size());
    this->bytes_ = this->serial_->read(this->read_buffer_.data(), out.size());
  } catch (const std::exception &) {
    return SerialCode::Value::READ_FAIL;
  }
  if (this->bytes_ != out.size()) {
    return SerialCode::Value::READ_BYTE_MISMATCH;
  }
  std::memcpy(out.data(), this->read_buffer_.data(), out.size());
  return SerialCode::Value::OK;
}

template <>
inline SerialCode Serial::read(std::vector<uint8_t> & out)
{
  std::lock_guard<std::mutex> read_guard(this->read_mutex_);
  return this->read_unsafe(out);
}

template <typename T>
inline SerialCode Serial::read_unsafe(T & out)
{
  static_assert(std::is_trivially_copyable_v<T>, "out type must be TriviallyCopyable for memcpy");

  if (!this->is_open()) {
    return SerialCode::Value::READ_NOT_OPENED;
  }
  try {
    this->read_buffer_.resize(sizeof(T));
    this->bytes_ = this->serial_->read(this->read_buffer_.data(), sizeof(T));
  } catch (const std::exception &) {
    return SerialCode::Value::READ_FAIL;
  }

  if (this->bytes_ != sizeof(T)) {
    return SerialCode::Value::READ_BYTE_MISMATCH;
  }

  std::memcpy(&out, this->read_buffer_.data(), sizeof(T));
  return SerialCode::Value::OK;
}

template <typename T>
inline SerialCode Serial::read(T & out)
{
  std::lock_guard<std::mutex> read_guard(this->read_mutex_);
  return this->read_unsafe(out);
}

template <>
inline SerialCode Serial::write_unsafe(std::vector<uint8_t> & in)
{
  if (!this->is_open()) {
    return SerialCode::Value::WRITE_NOT_OPENED;
  }
  try {
    this->write_buffer_.resize(in.size());
    std::memcpy(this->write_buffer_.data(), in.data(), in.size());
    this->bytes_ = this->serial_->write(this->write_buffer_.data(), this->write_buffer_.size());
  } catch (const std::exception &) {
    return SerialCode::Value::WRITE_FAIL;
  }
  if (this->bytes_ != this->write_buffer_.size()) {
    return SerialCode::Value::WRITE_BYTE_MISMATCH;
  }
  return SerialCode::Value::OK;
}

template <>
inline SerialCode Serial::write(std::vector<uint8_t> & in)
{
  std::lock_guard<std::mutex> write_guard(this->write_mutex_);
  return this->write_unsafe(in);
}

template <typename T>
inline SerialCode Serial::write_unsafe(T && in)
{
  static_assert(std::is_trivially_copyable_v<T>, "T must be TriviallyCopyable for wire send");

  if (!this->is_open()) {
    return SerialCode::Value::WRITE_NOT_OPENED;
  }
  try {
    this->write_buffer_.resize(sizeof(T));
    std::memcpy(this->write_buffer_.data(), &in, sizeof(T));
    this->bytes_ = this->serial_->write(this->write_buffer_.data(), this->write_buffer_.size());
  } catch (const std::exception &) {
    return SerialCode::Value::WRITE_FAIL;
  }
  if (this->bytes_ != this->write_buffer_.size()) {
    return SerialCode::Value::WRITE_BYTE_MISMATCH;
  }
  return SerialCode::Value::OK;
}

template <typename T>
inline SerialCode Serial::write(T && in)
{
  std::lock_guard<std::mutex> write_guard(this->write_mutex_);
  return this->write_unsafe(std::forward<T>(in));
}
