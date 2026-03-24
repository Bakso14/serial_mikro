#include "rclcpp/rclcpp.hpp"
#include "serial_mikro/serial_reader.hpp"
#include "std_msgs/msg/float64_multi_array.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include <chrono>

using namespace std::chrono_literals;

class SerialBridgeNode : public rclcpp::Node
{
public:
  SerialBridgeNode(const std::string &port = "/dev/ttyUSB1", unsigned int baud = 115200)
  : Node("serial_bridge_node"), reader_(port, baud)
  {
    if (!reader_.isOpen()) {
      RCLCPP_ERROR(this->get_logger(), "Gagal membuka serial %s", port.c_str());
      throw std::runtime_error("Serial tidak dapat dibuka");
    }

    subscription_ = this->create_subscription<std_msgs::msg::Float64MultiArray>(
      "real_wheel_controller_combined",
      10,
      std::bind(&SerialBridgeNode::onWheelCombined, this, std::placeholders::_1));
    
    ik_subscription_ = this->create_subscription<geometry_msgs::msg::Twist>(
      "cmd_vel_real",
      10,
      std::bind(&SerialBridgeNode::inversekinematics, this, std::placeholders::_1));

    timer_ = this->create_wall_timer(
      100ms,
      std::bind(&SerialBridgeNode::tickSerialRead, this));

    RCLCPP_INFO(this->get_logger(), "Serial bridge aktif: %s @ %u", port.c_str(), baud);
  }

private:
  void onWheelCombined(const std_msgs::msg::Float64MultiArray::SharedPtr msg)
  {
    if (msg->data.empty()) {
      RCLCPP_WARN(this->get_logger(), "Terima payload kosong di real_wheel_controller_combined");
      return;
    }

    std::string received;
    for (size_t i = 0; i < msg->data.size(); ++i) {
      if (i > 0) {
        received += ",";
      }
      received += std::to_string(msg->data[i]);
    }

    RCLCPP_INFO(this->get_logger(), "Received msg->data: %s", received.c_str());

    std::string payload = "2";
    for (size_t i = 0; i < msg->data.size(); ++i) {
      payload += ",";
      if(msg->data[i] < 0){
        payload += "1";
      }else{
        payload += "0";
      }
    }

    for (size_t i = 0; i < msg->data.size(); ++i) {
      payload += ",";
      if(msg->data[i]>0){
        payload += std::to_string(msg->data[i]);
      }else{
        payload += std::to_string(abs(msg->data[i]));
      }
      
    }

    if (reader_.sendData(payload)) {
      RCLCPP_INFO(this->get_logger(), "Kirim ke serial: %s", payload.c_str());
    } else {
      RCLCPP_ERROR(this->get_logger(), "Gagal kirim ke serial: %s", payload.c_str());
    }
  }

  void inversekinematics(const geometry_msgs::msg::Twist::SharedPtr msg ){
    // matrix transformasi inverse untuk robot omni 3 roda (wheel speed = matrix * [vx, vy, wz])
    std::array<double, 9> matrix_kecepatan = {
      -0.3333, 0.5774, 0.0317,
      -0.3333, -0.5774, 0.0317,
       0.6667, 0.0,    0.0317
    };

    double vx = msg->linear.x;
    double vy = msg->linear.y;
    double wz = msg->angular.z;

    double V1 = matrix_kecepatan[6] * vx + matrix_kecepatan[7] * vy + matrix_kecepatan[8] * wz;
    double V2 = matrix_kecepatan[3] * vx + matrix_kecepatan[4] * vy + matrix_kecepatan[5] * wz;
    double V3 = matrix_kecepatan[0] * vx + matrix_kecepatan[1] * vy + matrix_kecepatan[2] * wz;

    RCLCPP_INFO(this->get_logger(), "IK: V1=%.4f, V2=%.4f, V3=%.4f", V1, V2, V3);

    // Kirim data ke serial jika diperlukan (format diedit sesuai firmware pengendali)
    // Contoh: "2,dir1,dir2,dir3,abs1,abs2,abs3"
    std::string payload = "2";
    std::array<double, 3> Vs = {V1, V2, V3};
    for (auto w : Vs) {
      payload += ",";
      payload += (w < 0 ? "1" : "0");
    }
    for (auto w : Vs) {
      payload += ",";
      payload += std::to_string(std::llround(std::abs(w))); // pembulatan ke int untuk protokol serial
    }

    if (!reader_.sendData(payload)) {
      RCLCPP_ERROR(this->get_logger(), "Gagal kirim IK ke serial: %s", payload.c_str());
    }
  }

  void tickSerialRead()
  {
    if (reader_.readLine()) {
      auto raw = reader_.getRaw();
      RCLCPP_DEBUG(this->get_logger(), "Serial RX: %s", raw.c_str());
    }
  }

  SerialReader reader_;
  rclcpp::Subscription<std_msgs::msg::Float64MultiArray>::SharedPtr subscription_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr ik_subscription_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);

  std::string port = "/dev/ttyUSB1";
  unsigned int baud = 115200;

  if (argc > 1) {
    port = argv[1];
  }
  if (argc > 2) {
    baud = static_cast<unsigned int>(std::stoul(argv[2]));
  }

  auto node = std::make_shared<SerialBridgeNode>(port, baud);
  rclcpp::spin(node);
  rclcpp::shutdown();

  return 0;
}