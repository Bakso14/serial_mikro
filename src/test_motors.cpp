#include "rclcpp/rclcpp.hpp"
#include "serial_mikro/serial_reader.hpp"
#include <thread>

using namespace std::chrono_literals;

int main(){
    SerialReader reader("/dev/ttyUSB1", 115200);

    if (!reader.isOpen()) {
        std::cout << "Gagal membuka serial!" << std::endl;
        return 0;
    }

    std::this_thread::sleep_for(1s);

    while (true) {
        if (reader.readLine()) {
            std::string raw = reader.getRaw();
            auto values = reader.getValues();

            std::cout << "Raw = " << raw << std::endl;

            if (values.size() == 4) {
                std::cout << "Parsed = "
                          << values[0] << ", "
                          << values[1] << ", "
                          << values[2] << ", "
                          << values[3] << ", "
                          << values[4] << ", "
                          << values[5] << std::endl;
            }
            
        }

        auto data = reader.sendData("2,0,0,0,20,20,20");

        std::this_thread::sleep_for(100ms);
    }

    return 0;
}