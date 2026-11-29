#ifndef SC_VISION__INFER_BACKEND_HPP
#define SC_VISION__INFER_BACKEND_HPP

#include <memory>
#include <opencv2/core.hpp>
#include <string>

namespace infer
{

// Common interface for the model inference backends.
//
// Input:  continuous HxW CV_8UC3 BGR image, already resized to the model input.
// Output: non-owning CV_32F view of the model output; valid until run() is
//         called again, so parse it immediately.
class InferBackend
{
public:
  virtual ~InferBackend() = default;

  virtual void set_input(const cv::Mat & bgr_u8) = 0;
  virtual void run() = 0;
  virtual int output_count() const = 0;
  virtual cv::Mat output(int index = 0) = 0;
};

// backend: "openvino" / "axengine" / "ax650". Empty means the compile-time
// default (AX Engine if only that backend was built, otherwise OpenVINO).
std::unique_ptr<InferBackend> make_backend(
  const std::string & model_path, int input_w, int input_h, const std::string & backend,
  const std::string & device, int npu_mode = 3);

}  // namespace infer

#endif  // SC_VISION__INFER_BACKEND_HPP
