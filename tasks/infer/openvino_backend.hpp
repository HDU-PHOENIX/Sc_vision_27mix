#ifndef SC_VISION__OPENVINO_BACKEND_HPP
#define SC_VISION__OPENVINO_BACKEND_HPP

#include <openvino/openvino.hpp>

#include "tasks/infer/infer_backend.hpp"

namespace infer
{

class OpenVinoBackend : public InferBackend
{
public:
  OpenVinoBackend(
    const std::string & model_path, int input_w, int input_h, const std::string & device);

  void set_input(const cv::Mat & bgr_u8) override;
  void run() override;
  int output_count() const override;
  cv::Mat output(int index = 0) override;

private:
  int input_w_;
  int input_h_;
  ov::Core core_;
  ov::CompiledModel compiled_model_;
  ov::InferRequest request_;
};

}  // namespace infer

#endif  // SC_VISION__OPENVINO_BACKEND_HPP
