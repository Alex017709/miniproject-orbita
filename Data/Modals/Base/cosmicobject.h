#ifndef COSMICOBJECT_H
#define COSMICOBJECT_H

#include <string>
#include <stdexcept>
#include <cmath>
#include <utility>
#include "../../../Service/Logger.hpp"
#include "../../../Data/Interfaces/Id.h"

class CosmicObject{
    protected:
    static inline ID _idGenerator{"id.txt"};
    int _Id;
    std::string _Name; // ім'я
    float _Mas; // маса
    float _X; //координата Х
    float _Y; //координата У
    float  _Z; //Координата Z
    double _Speed; // Швидкість 
    const static int _lightSpeed = 299792458;
    void checkValid() const;
    public:
    CosmicObject(){
        Logger::log(LogType::INFO, "call to the base constructor");
        _Id = 0;
        _Name = "";
        _Mas = 0;
        _X = 0;
        _Y = 0;
        _Z = 0;
        _Speed = 0;
    }
    CosmicObject(std::string name, float mass, float x, float y, float z, double speed)
        : _Id(_idGenerator.autoUpdate()), _Name(std::move(name)), _Mas(mass),
          _X(x), _Y(y), _Z(z), _Speed(speed) {
        Logger::log(LogType::INFO, "call to the base constructor");
        checkValid();
    }
    ~CosmicObject(){Logger::log(LogType::INFO, "call to the desstructor");}
    std::string getName() const{ return _Name; }
    bool IsValid() const noexcept {
        return !_Name.empty() && std::isfinite(_Mas) && _Mas > 0 &&
               std::isfinite(_X) && std::isfinite(_Y) && std::isfinite(_Z) &&
               std::isfinite(_Speed) && _Speed >= 0 && _Speed <= _lightSpeed;
    }
    virtual std::string ShowInfo() const = 0;
};

#endif //COSMICOBJECT_H
