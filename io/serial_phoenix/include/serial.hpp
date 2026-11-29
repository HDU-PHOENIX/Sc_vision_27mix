#pragma once

#include <cstdint>
#include <cstring>
#include <exception>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <serial/serial.h>

namespace serial_phoenix
{

// Kept as a small local replacement for the ROS serial_driver config type.
// Only the baud rate is used by the current code; flow control / parity /
// stop bits / byte size are fixed to 8N1, which is what the C board uses.
struct SPconfig
{
  uint32_t baud_rate = 115200;

  explicit SPconfig(uint32_t baud = 115200) : baud_rate(baud) {}
};

struct SerialCode
{
  // 串口操作返回码
  enum class Value : int {
    NONE = 0,     // 未知状态
    OK = 1,       // 操作成功
    ILLEGAL = 2,  // 非法操作

    OPEN_FAIL = 10,           // 打开出现未知失败
    OPEN_OPENED = 11,         // 设备已打开
    OPEN_DEV_NOT_EXIST = 12,  // 设备不存在

    CLOSE_FAIL = 20,       // 关闭失败
    CLOSE_NOT_OPENED = 21, // 关闭时设备未打开
    CLOSE_READING = 22,    // 关闭时正在读取
    CLOSE_WRITING = 23,    // 关闭时正在写入

    READ_FAIL = 30,           // 读取失败
    READ_NOT_OPENED = 31,     // 读取时设备未打开
    READ_BYTE_MISMATCH = 32,  // 读取字节数不匹配
    READ_BUSY = 33,           // 读取时设备忙

    WRITE_FAIL = 40,           // 写入失败
    WRITE_NOT_OPENED = 41,     // 写入时设备未打开
    WRITE_BYTE_MISMATCH = 43,  // 写入字节数不匹配
    WRITE_BUSY = 42,           // 写入时设备忙
  };
  Value value{Value::NONE};

  constexpr SerialCode() = default;
  constexpr SerialCode(Value v) noexcept : value(v) {}

  constexpr explicit operator bool() const noexcept { return value == Value::OK; }
  constexpr bool operator!() const noexcept { return value != Value::OK; }
  constexpr Value code() const noexcept { return value; }
  constexpr int int_code() const noexcept { return static_cast<int>(value); }
  constexpr bool operator==(const bool & other) const noexcept
  {
    return (value == SerialCode::Value::OK) == other;
  }
};

/**
 * @brief 串口通信类
 *
 * 直接用仓库自带的 wjwwood/serial 实现，不依赖 ROS 的 serial_driver。
 */
class Serial
{
public:
  Serial() = default;
  ~Serial() = default;

  Serial(const Serial &) = delete;
  Serial & operator=(const Serial &) = delete;

  Serial(Serial && other) noexcept
  : serial_(std::move(other.serial_)),
    read_buffer_(std::move(other.read_buffer_)),
    write_buffer_(std::move(other.write_buffer_)),
    bytes_(other.bytes_)
  {
  }

  Serial & operator=(Serial && other) noexcept
  {
    if (this != &other) {
      serial_ = std::move(other.serial_);
      read_buffer_ = std::move(other.read_buffer_);
      write_buffer_ = std::move(other.write_buffer_);
      bytes_ = other.bytes_;
    }
    return *this;
  }

  SerialCode open(
    std::string port = "/dev/ttyACM0", std::shared_ptr<SPconfig> config = nullptr,
    size_t bytes_ = 32);

  bool is_open() const;

  bool SetByte(size_t bytes);

  SerialCode close();

  template <typename T>
  SerialCode read(T & out);

  template <typename T>
  SerialCode read_unsafe(T & out);

  template <typename T>
  SerialCode write(T && in);

  template <typename T>
  SerialCode write_unsafe(T && in);

private:
  std::unique_ptr<serial::Serial> serial_;

  std::vector<uint8_t> read_buffer_;
  std::vector<uint8_t> write_buffer_;
  std::mutex read_mutex_;
  std::mutex write_mutex_;

  size_t bytes_{0};
};

#include "serial_impl.hpp"

}  // namespace serial_phoenix
