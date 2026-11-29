#ifndef SC_VISION__AX_ENGINE_HPP
#define SC_VISION__AX_ENGINE_HPP

#include <memory>
#include <opencv2/core.hpp>
#include <string>

namespace infer
{

// Thin RAII wrapper around the AX650 AX Engine C API.
//
// The AX headers are deliberately kept out of this header: the implementation
// lives in ax_engine.cpp and is only compiled when USE_AX_ENGINE is defined.
class AxEngine
{
public:
  AxEngine(const std::string & model_path, int npu_mode = 3);
  ~AxEngine();

  AxEngine(const AxEngine &) = delete;
  AxEngine & operator=(const AxEngine &) = delete;

  // Input is the raw axmodel input buffer (u8 NHWC BGR for our models).
  void set_input(const void * data, size_t bytes);
  void run();
  int output_count() const;

  // Non-owning CV_32F view, valid until the next run().
  cv::Mat output(int index = 0);

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace infer

#endif  // SC_VISION__AX_ENGINE_HPP
