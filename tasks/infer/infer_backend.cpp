#include "tasks/infer/infer_backend.hpp"

#include <algorithm>
#include <cctype>
#include <opencv2/imgproc.hpp>
#include <stdexcept>

#ifdef USE_OPENVINO
#include "tasks/infer/openvino_backend.hpp"
#endif

#ifdef USE_AX_ENGINE
#include "tasks/infer/ax_engine.hpp"
#endif

namespace infer
{
namespace
{

std::string lower(std::string value)
{
  std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return value;
}

#ifdef USE_AX_ENGINE
class AxEngineBackend : public InferBackend
{
public:
  explicit AxEngineBackend(const std::string & model_path, int npu_mode)
  : engine_(model_path, npu_mode)
  {
  }

  void set_input(const cv::Mat & bgr_u8) override
  {
    if (bgr_u8.empty() || bgr_u8.type() != CV_8UC3 || !bgr_u8.isContinuous()) {
      throw std::runtime_error("AxEngineBackend: invalid input image");
    }
    // Pulsar2 does not perform BGR->RGB conversion for this model; the axmodel
    // was built with src_format RGB. Convert once on the CPU, reuse the buffer.
    cv::cvtColor(bgr_u8, rgb_input_, cv::COLOR_BGR2RGB);
    engine_.set_input(rgb_input_.data, rgb_input_.total() * rgb_input_.elemSize());
  }

  void run() override { engine_.run(); }
  int output_count() const override { return engine_.output_count(); }
  cv::Mat output(int index = 0) override { return engine_.output(index); }

private:
  AxEngine engine_;
  cv::Mat rgb_input_;
};
#endif

}  // namespace

std::unique_ptr<InferBackend> make_backend(
  const std::string & model_path, int input_w, int input_h, const std::string & backend,
  const std::string & device, int npu_mode)
{
  const auto name = lower(backend);
  bool want_ax = (name == "axengine" || name == "ax650" || name == "ax");

#ifdef USE_AX_ENGINE
#ifndef USE_OPENVINO
  if (name.empty()) want_ax = true;
#endif
#endif

  if (want_ax) {
    (void)input_w;
    (void)input_h;
    (void)device;
#ifdef USE_AX_ENGINE
    return std::make_unique<AxEngineBackend>(model_path, npu_mode);
#else
    throw std::runtime_error(
      "AX Engine backend requested but this build was configured with USE_AX_ENGINE=OFF");
#endif
  }

#ifdef USE_OPENVINO
  return std::make_unique<OpenVinoBackend>(model_path, input_w, input_h, device);
#else
  (void)input_w;
  (void)input_h;
  (void)device;
  throw std::runtime_error(
    "OpenVINO backend requested but this build was configured with USE_OPENVINO=OFF");
#endif
}

}  // namespace infer
