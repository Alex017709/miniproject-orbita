#include "../Data/Modals/CosmicObject/blackholes.h"
#include <string>
#include <cmath>
#include "../Service/Logger.hpp"

std::string Blackholes::ShowInfo() const {
    Logger::log(LogType::INFO, "call function the blackholes::ShowInfo");
    return "Name" + _Name + "\n" + "Maca" + std::to_string(_Mas) + "\n" + "X" + std::to_string(_X) + "\n" +
    "Y" + std::to_string(_Y) + "\n" + "Z" + std::to_string(_Z) + "\n" + "Speed" + std::to_string(_Speed) + "\n" +
    "EvenHorizonRadius" + std::to_string(_EvenHorizonRadius) + "\n"
    + "Spin" + std::to_string(_Spin) + "\n" + "Charge" + std::to_string(_Charge);
}

void Blackholes::writeToStream(std::ofstream& file) const {
    Logger::log(LogType::INFO, "call function the blackholes::writeToStream");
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
    file.write(reinterpret_cast<const char*>(&_EvenHorizonRadius), sizeof(_EvenHorizonRadius));
    file.write(reinterpret_cast<const char*>(&_Spin), sizeof(_Spin));
    file.write(reinterpret_cast<const char*>(&_Charge), sizeof(_Charge));
}

void Blackholes::readFromStream(std::ifstream& file) {
    Logger::log(LogType::INFO, "call function Blackholes::readFromStream");

    size_t nameLength = 0;
    file.read(reinterpret_cast<char*>(&nameLength), sizeof(nameLength));
    if (file.fail()) return;

    if (nameLength > 0) {
        _Name.resize(nameLength);
        file.read(&_Name[0], nameLength);
    } else {
        _Name.clear();
    }

    file.read(reinterpret_cast<char*>(&_Id), sizeof(_Id));
    file.read(reinterpret_cast<char*>(&_Mas), sizeof(_Mas));
    file.read(reinterpret_cast<char*>(&_X), sizeof(_X));
    file.read(reinterpret_cast<char*>(&_Y), sizeof(_Y));
    file.read(reinterpret_cast<char*>(&_Z), sizeof(_Z));
    file.read(reinterpret_cast<char*>(&_Speed), sizeof(_Speed));
    file.read(reinterpret_cast<char*>(&_EvenHorizonRadius), sizeof(_EvenHorizonRadius));
    file.read(reinterpret_cast<char*>(&_Spin), sizeof(_Spin));
    file.read(reinterpret_cast<char*>(&_Charge), sizeof(_Charge));
}

// The original database stored spin as a 32-bit int. New records use double
// and are distinguished by their type marker in Bridge.cpp.
void Blackholes::readLegacyFromStream(std::ifstream& file) {
    size_t nameLength = 0;
    file.read(reinterpret_cast<char*>(&nameLength), sizeof(nameLength));
    if (file.fail() || nameLength > 1024 * 1024) { file.setstate(std::ios::failbit); return; }
    _Name.resize(nameLength);
    if (nameLength) file.read(&_Name[0], nameLength);
    file.read(reinterpret_cast<char*>(&_Id), sizeof(_Id));
    file.read(reinterpret_cast<char*>(&_Mas), sizeof(_Mas));
    file.read(reinterpret_cast<char*>(&_X), sizeof(_X));
    file.read(reinterpret_cast<char*>(&_Y), sizeof(_Y));
    file.read(reinterpret_cast<char*>(&_Z), sizeof(_Z));
    file.read(reinterpret_cast<char*>(&_Speed), sizeof(_Speed));
    file.read(reinterpret_cast<char*>(&_EvenHorizonRadius), sizeof(_EvenHorizonRadius));
    int legacySpin = 0;
    file.read(reinterpret_cast<char*>(&legacySpin), sizeof(legacySpin));
    _Spin = static_cast<double>(legacySpin);
    file.read(reinterpret_cast<char*>(&_Charge), sizeof(_Charge));
}

float Blackholes::CalculateSchwarzschildRadius() const {
    Logger::log(LogType::INFO, "call function the blackholes::calculate");
    return std::isfinite(_Mas) && _Mas > 0 ? _Mas * 2953.25f : 0.0f;
}

double Blackholes::CalculateAccretionDiskEnergy() const {
    Logger::log(LogType::INFO, "call function the blackholes::calculate");
    if (!std::isfinite(_Mas) || _Mas <= 0) return 0.0;
    double eta = 0.057 + 0.363 * _Spin;
    return eta * _Mas; 
}
