#ifndef ID_H
#define ID_H

#include <fstream>
#include <string>

class ID {
    int _Id = 0;
    std::string _fileName = "last_id.txt";

public:
    ID() { readFile();}
    ID(const std::string& fileName) : _fileName(fileName) { readFile(); }
    ~ID() {}

    void readFile() {
        std::ifstream file(_fileName);
        if (file.is_open()) {
            file >> _Id;
            file.close();
        } else {
            _Id = 0;
            writeFile();
        }
    }

    void writeFile() const {
        std::ofstream file(_fileName);
        if (file.is_open()) {
            file << _Id;
            file.close();
        }
    }

    int lastId() const {
        return _Id;
    }

    int autoUpdate() {
        _Id++;
        writeFile();
        return _Id;
    }
};

#endif // ID_H
