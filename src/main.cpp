#include "LIVMapper.h"

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  rclcpp::NodeOptions options;
  options.allow_undeclared_parameters(true);
  options.automatically_declare_parameters_from_overrides(true);

  rclcpp::Node::SharedPtr unused;
  LIVMapper mapper(unused, "laserMapping", options);
  image_transport::ImageTransport it(mapper.node);
  mapper.initializeSubscribersAndPublishers(mapper.node, it);
  mapper.run(mapper.node);

  rclcpp::shutdown();
  return 0;
}
