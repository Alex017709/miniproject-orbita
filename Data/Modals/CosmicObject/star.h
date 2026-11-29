#ifndef STAR_H 
#define STAR_H

#include "../Base/cosmicobject.h"
#include <string>
#include "../../Interfaces/Ifilesereales.h"
#include <stdexcept>
#include "../../../Service/Logger.hpp"

class Star : public CosmicObject, public Ifilesereales{
    private:
    float _Radius;
    float _LightPower;
    int _Age;
    void checkValidRadiusAndAge() const {
        if (!std::isfinite(_Radius) || _Radius <= 0 || !std::isfinite(_LightPower) || _LightPower <= 0 || _Age <= 0)
            throw std::out_of_range("Star radius, luminosity, and age must be greater than zero.");
    }
    public:
    Star() : CosmicObject(){
        Logger::log(LogType::INFO, "call to the base constructor");
        _Radius = 0;
        _LightPower = 0;
        _Age = 0;
    }
    Star(std::string name, float mass, float x, float y, float z, double speed,
         float radius, float lightPower, int age)
        : CosmicObject(std::move(name), mass, x, y, z, speed),
          _Radius(radius), _LightPower(lightPower), _Age(age) {
        Logger::log(LogType::INFO, "call to the constructor");
        checkValidRadiusAndAge();
    }
    ~Star() {Logger::log(LogType::INFO, "call to the destructor");}
    std::string ShowInfo() const override;
    bool IsValid() const noexcept {
        return CosmicObject::IsValid() && std::isfinite(_Radius) && _Radius > 0 &&
               std::isfinite(_LightPower) && _LightPower > 0 && _Age > 0;
    }
    void writeToStream(std::ofstream& file) const  override;
    void readFromStream(std::ifstream& file) override;
    double CalculateLifetime() const;
    std::string GetSpectralClass() const;
    float CalculateSchwarzschildRadius() const;
};

#endif //STAR_H
