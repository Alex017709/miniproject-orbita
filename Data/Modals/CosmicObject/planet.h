#ifndef PLANET_H
#define PLANET_H

#include "../Base/cosmicobject.h"
#include "../../Interfaces/Ifilesereales.h"
#include <cmath>
#include <stdexcept>
#include <utility>

class Planet : public CosmicObject, public Ifilesereales {
private:
    float _Radius;
    int _DistanceFromStar;
    bool _HasAtmosfere;
    int _SatelLitesCount;
    int _SpinSpeed;

    void checkValid() const {
        if (!std::isfinite(_Radius) || _Radius <= 0 || _DistanceFromStar < 0 ||
            _SatelLitesCount < 0 || _SpinSpeed <= 0)
            throw std::out_of_range("Planet radius and spin must be positive; distance and satellite count cannot be negative.");
    }

public:
    Planet() : CosmicObject(), _Radius(0), _DistanceFromStar(0), _HasAtmosfere(false),
               _SatelLitesCount(0), _SpinSpeed(0) {}

    Planet(std::string name, float mass, float x, float y, float z, double speed,
           float radius, int distanceFromStar, bool hasAtmosphere, int satellites, int spinSpeed)
        : CosmicObject(std::move(name), mass, x, y, z, speed), _Radius(radius),
          _DistanceFromStar(distanceFromStar), _HasAtmosfere(hasAtmosphere),
          _SatelLitesCount(satellites), _SpinSpeed(spinSpeed) {
        checkValid();
        Logger::log(LogType::INFO, "Planet constructed");
    }

    ~Planet() { Logger::log(LogType::INFO, "Planet destroyed"); }

    std::string ShowInfo() const override;
    bool IsValid() const noexcept {
        return CosmicObject::IsValid() && std::isfinite(_Radius) && _Radius > 0 &&
               _DistanceFromStar >= 0 && _SatelLitesCount >= 0 && _SpinSpeed > 0;
    }
    void writeToStream(std::ofstream& file) const override;
    void readFromStream(std::ifstream& file) override;
    double CalculateSurfaceGravity() const;
};

#endif // PLANET_H
