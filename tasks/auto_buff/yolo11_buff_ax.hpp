#ifndef AUTO_BUFF__YOLO11_BUFF_AX_HPP
#define AUTO_BUFF__YOLO11_BUFF_AX_HPP

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

namespace auto_buff
{

// Placeholder for the AX650 build until a buff .axmodel is available.
// The interface mirrors yolo11_buff.hpp so that Buff_Detector compiles and the
// standard auto-aim path can run without loading a buff model.
const std::vector<std::string> class_names = {"buff", "r"};

class YOLO11_BUFF
{
public:
  struct Object
  {
    cv::Rect_<float> rect;
    int label;
    float prob;
    std::vector<cv::Point2f> kpt;
  };

  explicit YOLO11_BUFF(const std::string & config);

  std::vector<Object> get_multicandidateboxes(cv::Mat & image);
  std::vector<Object> get_onecandidatebox(cv::Mat & image);
};

}  // namespace auto_buff

#endif  // AUTO_BUFF__YOLO11_BUFF_AX_HPP
