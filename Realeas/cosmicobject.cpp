#include "../Data/Modals/Base/cosmicobject.h"
#include <stdexcept>

void CosmicObject::checkValid() const {
    if (!std::isfinite(_Mas) || _Mas <= 0)
        throw std::out_of_range("Mass must be a finite value greater than zero.");
    if (!std::isfinite(_Speed) || _Speed < 0 || _Speed > _lightSpeed)
        throw std::out_of_range("Speed must be between zero and the speed of light.");
    if (!std::isfinite(_X) || !std::isfinite(_Y) || !std::isfinite(_Z))
        throw std::out_of_range("Coordinates must be finite values.");
}
