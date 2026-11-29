#ifndef IFILESEREALES_h
#define IFILESEREALES_h

#include <fstream>

class Ifilesereales{
    public: virtual void writeToStream(std::ofstream& file) const  = 0;
    virtual void readFromStream(std::ifstream& file) = 0;
};

#endif //IFILESEREALES_h
