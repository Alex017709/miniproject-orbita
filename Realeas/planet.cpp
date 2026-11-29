#include "../Data/Modals/CosmicObject/planet.h"
#include <string>
#include <cmath>
#include "../Service/Logger.hpp"

std::string Planet::ShowInfo() const{
    Logger::log(LogType::INFO, "call function the planet::showinfo");    
    std::string s = "false";
    if(_HasAtmosfere) s = "true";
    return "Name" + _Name + "\n" + "Maca" + std::to_string(_Mas) + "\n" + "X" + std::to_string(_X) + "\n" +
    "Y" + std::to_string(_Y) + "\n" + "Z" + std::to_string(_Z) + "\n" + "Speed" + std::to_string(_Speed) + "\n" +
    "Radius" + std::to_string(_Radius) + "\n"
    + "DistanceFromStar" + std::to_string(_DistanceFromStar) + "\n" + "_HasAtmosfere" + s + "\n"
    + "SatelLitesCount" + std::to_string(_SatelLitesCount) + "\n" + "SpinSpeed" + std::to_string(_SpinSpeed);
}

void Planet::writeToStream(std::ofstream& file) const {
    Logger::log(LogType::INFO, "call function the planet::writetostream");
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
    file.write(reinterpret_cast<const char*>(&_DistanceFromStar), sizeof(_DistanceFromStar));
    file.write(reinterpret_cast<const char*>(&_HasAtmosfere), sizeof(_HasAtmosfere));
    file.write(reinterpret_cast<const char*>(&_SatelLitesCount), sizeof(_SatelLitesCount));
    file.write(reinterpret_cast<const char*>(&_SpinSpeed), sizeof(_SpinSpeed));
}

void Planet::readFromStream(std::ifstream& file){
    Logger::log(LogType::INFO, "call function the planet::readfromstream");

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
    file.read(reinterpret_cast<char*>(&_DistanceFromStar), sizeof(_DistanceFromStar));
    file.read(reinterpret_cast<char*>(&_HasAtmosfere), sizeof(_HasAtmosfere));
    file.read(reinterpret_cast<char*>(&_SatelLitesCount), sizeof(_SatelLitesCount));
    file.read(reinterpret_cast<char*>(&_SpinSpeed), sizeof(_SpinSpeed));
}

double Planet::CalculateSurfaceGravity() const {
    Logger::log(LogType::INFO, "call function the planet::calculate");
    if (!std::isfinite(_Mas) || !std::isfinite(_Radius) || _Mas <= 0 || _Radius <= 0) return 0.0;
    const double G = 6.6743e-11;     
    return (G * static_cast<double>(_Mas)) / (static_cast<double>(_Radius) * _Radius);
}
