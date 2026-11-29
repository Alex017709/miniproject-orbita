#include "../Data/Modals/CosmicObject/Star.h"
#include <string>
#include <cmath>
#include "../Service/Logger.hpp"

std::string Star::ShowInfo() const{
    Logger::log(LogType::INFO, "call function the star::showinfo");
    return "Name" + _Name + "\n" + "Maca" + std::to_string(_Mas) + "\n" + "X" + std::to_string(_X) + "\n" +
    "Y" + std::to_string(_Y) + "\n" + "Z" + std::to_string(_Z) + "\n" + "Speed" + std::to_string(_Speed) + "\n" +
    "Radius" + std::to_string(_Radius) + "\n"
    + "_LightPower" + std::to_string(_LightPower) + "\n" + "_Age" + std::to_string(_Age);
}

void Star::writeToStream(std::ofstream& file) const {
    Logger::log(LogType::INFO, "call function the star::writetostream");
    size_t nameLen = _Name.size();
    file.write(reinterpret_cast<const char*>(&nameLen), sizeof(nameLen));
    
    if (nameLen > 0) {
        file.write(_Name.c_str(), nameLen);
    }
    file.write(reinterpret_cast<const char*>(&_Id), sizeof(_Id));
    file.write(reinterpret_cast<const char*>(&_Mas), sizeof(_Mas));
    file.write(reinterpret_cast<const char*>(&_X), sizeof(_X));
    file.write(reinterpret_cast<const char*>(&_Y), sizeof(_Y));
    file.write(reinterpret_cast<const char*>(&_Z), sizeof(_Z));
    file.write(reinterpret_cast<const char*>(&_Speed), sizeof(_Speed));
    file.write(reinterpret_cast<const char*>(&_Radius), sizeof(_Radius));
    file.write(reinterpret_cast<const char*>(&_LightPower), sizeof(_LightPower));
    file.write(reinterpret_cast<const char*>(&_Age), sizeof(_Age));
}

void Star::readFromStream(std::ifstream& file) {
    Logger::log(LogType::INFO, "call function the star::readfromstream");

    size_t nameLen = 0;
    file.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
    if (file.fail()) return;

    if (nameLen > 0) {
        _Name.resize(nameLen);
        file.read(&_Name[0], nameLen);
    } else {
        _Name.clear();
    }

    file.read(reinterpret_cast<char*>(&_Id), sizeof(_Id));
    file.read(reinterpret_cast<char*>(&_Mas), sizeof(_Mas));
    file.read(reinterpret_cast<char*>(&_X), sizeof(_X));
    file.read(reinterpret_cast<char*>(&_Y), sizeof(_Y));
    file.read(reinterpret_cast<char*>(&_Z), sizeof(_Z));
    file.read(reinterpret_cast<char*>(&_Speed), sizeof(_Speed));
    file.read(reinterpret_cast<char*>(&_Radius), sizeof(_Radius));
    file.read(reinterpret_cast<char*>(&_LightPower), sizeof(_LightPower));
    file.read(reinterpret_cast<char*>(&_Age), sizeof(_Age));
}


double Star::CalculateLifetime() const{
    Logger::log(LogType::INFO, "call function the star::calculate");
    if (!std::isfinite(_Mas) || !std::isfinite(_LightPower) || _Mas <= 0 || _LightPower <= 0) return 0.0;
    return 1e10 * (static_cast<double>(_Mas) / _LightPower);
}

std::string Star::GetSpectralClass() const {
    Logger::log(LogType::INFO, "call function the star::spectralclass");
    if (!std::isfinite(_LightPower) || !std::isfinite(_Mas) || _LightPower <= 0.0 || _Mas <= 0.0) return "Unknown";
    double estimatedTemperature = 5778.0 * std::pow(_LightPower / std::pow(_Mas, 1.6), 0.25);
    if (estimatedTemperature >= 30000.0) return "O";
    if (estimatedTemperature >= 10000.0) return "B";
    if (estimatedTemperature >= 7500.0)  return "A";
    if (estimatedTemperature >= 6000.0)  return "F";
    if (estimatedTemperature >= 5200.0)  return "G"; 
    if (estimatedTemperature >= 3700.0)  return "K";
    return "M";
}

float Star::CalculateSchwarzschildRadius() const {
    Logger::log(LogType::INFO, "call function the calculate");
    return std::isfinite(_Mas) && _Mas > 0 ? _Mas * 2953.25f : 0.0f;
}
