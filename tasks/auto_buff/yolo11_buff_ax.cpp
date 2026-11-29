#include "yolo11_buff_ax.hpp"

#include "tools/logger.hpp"

namespace auto_buff
{

YOLO11_BUFF::YOLO11_BUFF(const std::string & config)
{
  (void)config;
  tools::logger()->warn(
    "[YOLO11_BUFF] No AX650 buff model configured; buff detection is disabled. "
    "Add a converted .axmodel and wire it here when available.");
}

std::vector<YOLO11_BUFF::Object> YOLO11_BUFF::get_multicandidateboxes(cv::Mat & image)
{
  (void)image;
  return {};
}

std::vector<YOLO11_BUFF::Object> YOLO11_BUFF::get_onecandidatebox(cv::Mat & image)
{
  (void)image;
  return {};
}

}  // namespace auto_buff
