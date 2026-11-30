#include "tasks/infer/ax_engine.hpp"

#include <ax_engine_api.h>
#include <ax_sys_api.h>

#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace infer
{
namespace
{
constexpr AX_U32 kCmmAlignSize = 128;
constexpr const char * kCmmSessionName = "sc_vision";

void check(AX_S32 ret, const char * what)
{
  if (ret != 0) {
    throw std::runtime_error(
      std::string("AxEngine: ") + what + " failed, ret=" + std::to_string(ret));
  }
}

// AX_ENGINE_Init / AX_SYS_Init are process-wide. Keep them in one shared
// runtime so constructing several models (main detector, buff, ...) does not
// call Init/Deinit repeatedly.
struct AxRuntime
{
  AxRuntime()
  {
    check(AX_SYS_Init(), "AX_SYS_Init");
    AX_ENGINE_NPU_ATTR_T attr{};
    attr.eHardMode = AX_ENGINE_VIRTUAL_NPU_DISABLE;
    auto ret = AX_ENGINE_Init(&attr);
    if (ret != 0) {
      AX_SYS_Deinit();
      check(ret, "AX_ENGINE_Init");
    }
  }

  ~AxRuntime()
  {
    AX_ENGINE_Deinit();
    AX_SYS_Deinit();
  }
};

std::shared_ptr<AxRuntime> runtime()
{
  static std::shared_ptr<AxRuntime> rt = std::make_shared<AxRuntime>();
  return rt;
}

std::vector<char> read_file(const std::string & path)
{
  std::ifstream fs(path, std::ios::binary);
  if (!fs.is_open()) {
    throw std::runtime_error("AxEngine: cannot open model: " + path);
  }
  fs.seekg(0, std::ios::end);
  const auto size = static_cast<size_t>(fs.tellg());
  fs.seekg(0, std::ios::beg);
  std::vector<char> data(size);
  fs.read(data.data(), static_cast<std::streamsize>(size));
  if (!fs) {
    throw std::runtime_error("AxEngine: failed to read model: " + path);
  }
  return data;
}

void free_buffer(AX_ENGINE_IO_BUFFER_T & buffer)
{
  if (buffer.phyAddr != 0 || buffer.pVirAddr != nullptr) {
    AX_SYS_MemFree(buffer.phyAddr, buffer.pVirAddr);
  }
  buffer.phyAddr = 0;
  buffer.pVirAddr = nullptr;
  buffer.nSize = 0;
}

void free_io(AX_ENGINE_IO_T & io)
{
  if (io.pInputs != nullptr) {
    for (AX_U32 i = 0; i < io.nInputSize; ++i) free_buffer(io.pInputs[i]);
    delete[] io.pInputs;
    io.pInputs = nullptr;
  }
  if (io.pOutputs != nullptr) {
    for (AX_U32 i = 0; i < io.nOutputSize; ++i) free_buffer(io.pOutputs[i]);
    delete[] io.pOutputs;
    io.pOutputs = nullptr;
  }
  io.nInputSize = 0;
  io.nOutputSize = 0;
}

// Different AX650 SDK versions declare AX_SYS_MemAllocCached with either
// AX_U64* or AX_ADDR* as the physical-address parameter. Derive the type from
// the header instead of hard-coding one of them.
template <typename>
struct FirstArgument;
template <typename R, typename A, typename... Rest>
struct FirstArgument<R (*)(A, Rest...)>
{
  using type = A;
};
using MemAllocPhyPtr = typename FirstArgument<decltype(&AX_SYS_MemAllocCached)>::type;
using MemAllocPhy = std::remove_pointer_t<MemAllocPhyPtr>;

void alloc_buffer(AX_ENGINE_IO_BUFFER_T & buffer, AX_U32 size, const char * what, int index)
{
  buffer.nSize = size;
  MemAllocPhy phy_addr = 0;
  auto ret = AX_SYS_MemAllocCached(
    &phy_addr, &buffer.pVirAddr, size, kCmmAlignSize,
    reinterpret_cast<const AX_S8 *>(kCmmSessionName));
  if (ret != 0) {
    throw std::runtime_error(
      std::string("AxEngine: allocate ") + what + "[" + std::to_string(index) +
      "] failed, ret=" + std::to_string(ret));
  }
  buffer.phyAddr = static_cast<decltype(buffer.phyAddr)>(phy_addr);
}

}  // namespace

struct AxEngine::Impl
{
  std::shared_ptr<AxRuntime> runtime;
  AX_ENGINE_HANDLE handle = nullptr;
  AX_ENGINE_IO_INFO_T * io_info = nullptr;
  AX_ENGINE_IO_T io{};
  std::vector<char> model_buffer;
  int npu_mode = 3;

  ~Impl()
  {
    free_io(io);
    if (handle != nullptr) {
      AX_ENGINE_DestroyHandle(handle);
      handle = nullptr;
    }
  }
};

AxEngine::AxEngine(const std::string & model_path, int npu_mode)
: impl_(std::make_unique<Impl>())
{
  impl_->runtime = runtime();
  impl_->npu_mode = npu_mode;
  impl_->model_buffer = read_file(model_path);

  check(
    AX_ENGINE_CreateHandle(
      &impl_->handle, impl_->model_buffer.data(),
      static_cast<AX_U32>(impl_->model_buffer.size())),
    "AX_ENGINE_CreateHandle");
  check(AX_ENGINE_CreateContext(impl_->handle), "AX_ENGINE_CreateContext");
  check(AX_ENGINE_GetIOInfo(impl_->handle, &impl_->io_info), "AX_ENGINE_GetIOInfo");

  if (impl_->io_info->nInputSize != 1) {
    throw std::runtime_error("AxEngine: exactly one input is supported");
  }

  impl_->io.pInputs = new AX_ENGINE_IO_BUFFER_T[impl_->io_info->nInputSize]{};
  impl_->io.nInputSize = impl_->io_info->nInputSize;
  for (AX_U32 i = 0; i < impl_->io.nInputSize; ++i) {
    alloc_buffer(impl_->io.pInputs[i], impl_->io_info->pInputs[i].nSize, "input", i);
  }

  impl_->io.pOutputs = new AX_ENGINE_IO_BUFFER_T[impl_->io_info->nOutputSize]{};
  impl_->io.nOutputSize = impl_->io_info->nOutputSize;
  for (AX_U32 i = 0; i < impl_->io.nOutputSize; ++i) {
    alloc_buffer(impl_->io.pOutputs[i], impl_->io_info->pOutputs[i].nSize, "output", i);
  }
}

AxEngine::~AxEngine() = default;

void AxEngine::set_input(const void * data, size_t bytes)
{
  if (impl_ == nullptr || impl_->io.nInputSize < 1) {
    throw std::runtime_error("AxEngine: not initialized");
  }
  const auto & input = impl_->io.pInputs[0];
  if (bytes != input.nSize) {
    throw std::runtime_error(
      "AxEngine: input size mismatch, expected " + std::to_string(input.nSize) + " bytes, got " +
      std::to_string(bytes));
  }
  std::memcpy(input.pVirAddr, data, bytes);
}

void AxEngine::run()
{
  check(AX_ENGINE_RunSync(impl_->handle, &impl_->io), "AX_ENGINE_RunSync");
}

int AxEngine::output_count() const
{
  if (impl_ == nullptr || impl_->io_info == nullptr) return 0;
  return static_cast<int>(impl_->io_info->nOutputSize);
}

cv::Mat AxEngine::output(int index)
{
  if (impl_ == nullptr || index < 0 || static_cast<AX_U32>(index) >= impl_->io.nOutputSize) {
    throw std::runtime_error("AxEngine: invalid output index");
  }

  const auto & meta = impl_->io_info->pOutputs[index];
  const auto & buffer = impl_->io.pOutputs[index];

  if (meta.eDataType != AX_ENGINE_DT_FLOAT32) {
    throw std::runtime_error("AxEngine: only FP32 outputs are supported");
  }
  if (meta.nShapeSize < 3) {
    throw std::runtime_error("AxEngine: output tensor must have at least 3 dimensions");
  }

  const int rows = meta.pShape[meta.nShapeSize - 2];
  const int cols = meta.pShape[meta.nShapeSize - 1];
  if (rows <= 0 || cols <= 0) {
    throw std::runtime_error("AxEngine: invalid output tensor shape");
  }

  const auto expected = static_cast<size_t>(rows) * static_cast<size_t>(cols) * sizeof(float);
  if (buffer.nSize < expected) {
    throw std::runtime_error(
      "AxEngine: output buffer too small, expected " + std::to_string(expected) +
      " bytes, got " + std::to_string(buffer.nSize));
  }

  return cv::Mat(rows, cols, CV_32F, buffer.pVirAddr);
}

}  // namespace infer
