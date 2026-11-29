#include "tasks/infer/openvino_backend.hpp"

#include <stdexcept>

namespace infer
{

OpenVinoBackend::OpenVinoBackend(
  const std::string & model_path, int input_w, int input_h, const std::string & device)
: input_w_(input_w), input_h_(input_h)
{
  auto model = core_.read_model(model_path);
  ov::preprocess::PrePostProcessor ppp(model);
  auto & input = ppp.input();

  input.tensor()
    .set_element_type(ov::element::u8)
    .set_shape({1, input_h_, input_w_, 3})
    .set_layout("NHWC")
    .set_color_format(ov::preprocess::ColorFormat::BGR);

  input.model().set_layout("NCHW");

  input.preprocess()
    .convert_element_type(ov::element::f32)
    .convert_color(ov::preprocess::ColorFormat::RGB)
    .scale(255.0);

  model = ppp.build();
  compiled_model_ = core_.compile_model(
    model, device.empty() ? "CPU" : device,
    ov::hint::performance_mode(ov::hint::PerformanceMode::LATENCY));
  request_ = compiled_model_.create_infer_request();
}

void OpenVinoBackend::set_input(const cv::Mat & bgr_u8)
{
  if (
    bgr_u8.empty() || bgr_u8.type() != CV_8UC3 || bgr_u8.cols != input_w_ ||
    bgr_u8.rows != input_h_ || !bgr_u8.isContinuous()) {
    throw std::runtime_error("OpenVinoBackend: invalid input image");
  }

  ov::Tensor input_tensor(ov::element::u8, {1, input_h_, input_w_, 3}, bgr_u8.data);
  request_.set_input_tensor(input_tensor);
}

void OpenVinoBackend::run() { request_.infer(); }

int OpenVinoBackend::output_count() const
{
  return static_cast<int>(compiled_model_.outputs().size());
}

cv::Mat OpenVinoBackend::output(int index)
{
  auto output_tensor = request_.get_output_tensor(index);
  auto shape = output_tensor.get_shape();
  if (shape.size() != 3) {
    throw std::runtime_error("OpenVinoBackend: expected a 3-D output tensor");
  }
  return cv::Mat(
    static_cast<int>(shape[1]), static_cast<int>(shape[2]), CV_32F, output_tensor.data());
}

}  // namespace infer
