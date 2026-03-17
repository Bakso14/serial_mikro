#ifndef SERIAL_READER_HPP
#define SERIAL_READER_HPP

#include <boost/asio.hpp>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>

class SerialReader
{
public:
    SerialReader(const std::string& port, unsigned int baud)
        : io_(),
          serial_(io_)
    {
        try {
            serial_.open(port);

            serial_.set_option(boost::asio::serial_port_base::baud_rate(baud));
            serial_.set_option(boost::asio::serial_port_base::character_size(8));
            serial_.set_option(boost::asio::serial_port_base::stop_bits(
                boost::asio::serial_port_base::stop_bits::one));
            serial_.set_option(boost::asio::serial_port_base::parity(
                boost::asio::serial_port_base::parity::none));
            serial_.set_option(boost::asio::serial_port_base::flow_control(
                boost::asio::serial_port_base::flow_control::none));

            is_open_ = true;

        } catch (const std::exception& e) {
            std::cerr << "Serial open error: " << e.what() << std::endl;
            is_open_ = false;
        }
    }

    // Apakah serial berhasil dibuka
    bool isOpen() const {
        return is_open_;
    }

    // Membaca 1 line + parsing
    bool readLine()
    {
        if (!is_open_) return false;

        try {
            boost::asio::read_until(serial_, buffer_, '\n');

            std::istream is(&buffer_);
            std::getline(is, raw_line_);

            parseCSV(raw_line_);
            return true;

        } catch (...) {
            return false;
        }
    }

    // Mengambil raw data string yang diterima
    std::string getRaw() const {
        return raw_line_;
    }

    // Mengambil hasil parsing
    std::vector<float> getValues() const {
        return values_;
    }

    bool sendData(const std::string &msg)
    {
        if (!serial_.is_open()) return false;

        std::string data = msg + "\r\n";

        try {
            boost::asio::write(serial_, boost::asio::buffer(msg));
        }
        catch (...) {
            return false;
        }

        return true;
    }

    bool control1motor(uint8_t nomor_motor, const std::string &msg){

        std::string motor_code;
        std::string data;

        if(nomor_motor==1){
            motor_code = "94";
        }else if(nomor_motor==2){
            motor_code = "7";
        }else if(nomor_motor==3){
            motor_code = "10";
        } else {
            return false;
        }

        data = motor_code + msg;
        return sendData(data);
    }
    
    bool serentak3motor(const std::string &msg){
        return sendData(msg);
    }

    bool serentak3motor_waktu(const std::string &msg){
        return sendData(msg);
    }

    bool serentak3motor_jarak(const std::string &msg){
        return sendData(msg);
    }

private:
    // Parsing string CSV "255,255,100,0.9"
    void parseCSV(const std::string& line)
    {
        values_.clear();

        std::stringstream ss(line);
        std::string item;

        while (std::getline(ss, item, ',')) {
            try {
                values_.push_back(std::stof(item));
            } catch (...) {
                // Jika error convert, skip
            }
        }
    }

    bool is_open_ = false;
    boost::asio::io_service io_;
    boost::asio::serial_port serial_;

    boost::asio::streambuf buffer_;
    std::string raw_line_;
    std::vector<float> values_;
};

#endif
