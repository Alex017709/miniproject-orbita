#ifndef BLACKHOLES_H
#define BLACKHOLES_H

#include "../Base/cosmicobject.h"
#include "../../Interfaces/Ifilesereales.h"
#include <cmath>
#include <stdexcept>
#include <utility>

class Blackholes : public CosmicObject, public Ifilesereales {
private:
    float _EvenHorizonRadius;
    double _Spin;
    float _Charge;

    void checkValid() const {
        if (!std::isfinite(_EvenHorizonRadius) || _EvenHorizonRadius <= 0 ||
            !std::isfinite(_Spin) || _Spin < 0 || _Spin > 1 || !std::isfinite(_Charge))
            throw std::out_of_range("Black hole radius must be positive, spin must be from zero to one, and charge must be finite.");
    }

public:
    Blackholes() : CosmicObject(), _EvenHorizonRadius(0), _Spin(0), _Charge(0) {}

    Blackholes(std::string name, float mass, float x, float y, float z, double speed,
               float horizonRadius, double spin, float charge)
        : CosmicObject(std::move(name), mass, x, y, z, speed),
          _EvenHorizonRadius(horizonRadius), _Spin(spin), _Charge(charge) {
        checkValid();
        Logger::log(LogType::INFO, "Black hole constructed");
    }

    ~Blackholes() { Logger::log(LogType::INFO, "Black hole destroyed"); }

    std::string ShowInfo() const override;
    bool IsValid() const noexcept {
        return CosmicObject::IsValid() && std::isfinite(_EvenHorizonRadius) && _EvenHorizonRadius > 0 &&
               std::isfinite(_Spin) && _Spin >= 0 && _Spin <= 1 && std::isfinite(_Charge);
    }
    void writeToStream(std::ofstream& file) const override;
    void readFromStream(std::ifstream& file) override;
    void readLegacyFromStream(std::ifstream& file);
    float CalculateSchwarzschildRadius() const;
    double CalculateAccretionDiskEnergy() const;
};

#endif // BLACKHOLES_H
