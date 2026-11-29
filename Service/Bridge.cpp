#include "../Data/Modals/CosmicObject/star.h"
#include "../Data/Modals/CosmicObject/planet.h"
#include "../Data/Modals/CosmicObject/blackholes.h"
#include "MemoryService.hpp"
#include "Logger.hpp"
#include <string>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <cctype>

// Глобальна змінна для безпечного повернення рядків у C-розширеннях
static std::string g_lastInfo;

static std::string normalizedName(std::string name) {
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return name;
}

// observatory_data.bin is a mixed-type stream: each record starts with a type
// marker, so it must be read through LoadAllObjects' format, not as vector<T>.
static bool containsName(const char* filename, const std::string& name) {
    std::error_code fsError;
    if (!filename || !std::filesystem::exists(filename, fsError) || fsError) return false;
    std::ifstream file(filename, std::ios::binary);
    if (!file) return false;
    const auto target = normalizedName(name);
    while (file.peek() != EOF) {
        int type = 0;
        file.read(reinterpret_cast<char*>(&type), sizeof(type));
        if (!file) return false;
        std::string found;
        if (type == 1) { Star obj; obj.readFromStream(file); found = obj.getName(); }
        else if (type == 2) { Planet obj; obj.readFromStream(file); found = obj.getName(); }
        else if (type == 3) { Blackholes obj; obj.readLegacyFromStream(file); found = obj.getName(); }
        else if (type == 13) { Blackholes obj; obj.readFromStream(file); found = obj.getName(); }
        else return false;
        if (!file) return false;
        if (normalizedName(found) == target) return true;
    }
    return false;
}

static bool deleteNameFromUnifiedFile(const char* filename, const std::string& name) {
    if (!filename || !std::filesystem::exists(filename)) return false;
    const std::filesystem::path sourcePath(filename);
    const std::filesystem::path tempPath = sourcePath.string() + ".tmp";
    const std::filesystem::path backupPath = sourcePath.string() + ".bak";
    std::ifstream input(sourcePath, std::ios::binary);
    std::ofstream output(tempPath, std::ios::binary | std::ios::trunc);
    if (!input || !output) return false;

    const std::string target = normalizedName(name);
    bool removed = false;
    while (input.peek() != EOF) {
        int type = 0;
        input.read(reinterpret_cast<char*>(&type), sizeof(type));
        if (!input) { output.close(); std::filesystem::remove(tempPath); return false; }

        std::string recordName;
        if (type == 1) {
            Star obj; obj.readFromStream(input); recordName = obj.getName();
            if (!input) { output.close(); std::filesystem::remove(tempPath); return false; }
            if (normalizedName(recordName) != target) { output.write(reinterpret_cast<const char*>(&type), sizeof(type)); obj.writeToStream(output); }
        } else if (type == 2) {
            Planet obj; obj.readFromStream(input); recordName = obj.getName();
            if (!input) { output.close(); std::filesystem::remove(tempPath); return false; }
            if (normalizedName(recordName) != target) { output.write(reinterpret_cast<const char*>(&type), sizeof(type)); obj.writeToStream(output); }
        } else if (type == 3 || type == 13) {
            Blackholes obj;
            if (type == 3) obj.readLegacyFromStream(input); else obj.readFromStream(input);
            recordName = obj.getName();
            if (!input) { output.close(); std::filesystem::remove(tempPath); return false; }
            if (normalizedName(recordName) != target) {
                const int currentBlackholeType = 13;
                output.write(reinterpret_cast<const char*>(&currentBlackholeType), sizeof(currentBlackholeType));
                obj.writeToStream(output);
            }
        } else {
            output.close(); std::filesystem::remove(tempPath); return false;
        }
        if (normalizedName(recordName) == target) removed = true;
        if (!output) { output.close(); std::filesystem::remove(tempPath); return false; }
    }
    input.close();
    output.close();
    if (!output || !removed) { std::filesystem::remove(tempPath); return false; }

    std::error_code ec;
    std::filesystem::remove(backupPath, ec);
    ec.clear();
    std::filesystem::rename(sourcePath, backupPath, ec);
    if (ec) { std::filesystem::remove(tempPath); return false; }
    std::filesystem::rename(tempPath, sourcePath, ec);
    if (ec) {
        std::error_code restoreError;
        std::filesystem::rename(backupPath, sourcePath, restoreError);
        std::filesystem::remove(tempPath);
        return false;
    }
    std::filesystem::remove(backupPath, ec);
    return true;
}

extern "C" {

    // ==================== STAR ====================
    __declspec(dllexport) Star* CreateStar(
        const char* name, float mass, float x, float y, float z, double speed,
        float radius, float lightPower, int age)
    {
        return new Star(std::string(name), mass, x, y, z, speed, radius, lightPower, age);
    }

    __declspec(dllexport) const char* GetStarInfo(Star* obj) {
        if (!obj) return "";
        g_lastInfo = obj->ShowInfo();
        return g_lastInfo.c_str();
    }

    __declspec(dllexport) double GetStarLifetime(Star* obj) {
        return obj ? obj->CalculateLifetime() : 0.0;
    }

    __declspec(dllexport) const char* GetStarSpectralClass(Star* obj) {
        if (!obj) return "N/A";
        g_lastInfo = obj->GetSpectralClass();
        return g_lastInfo.c_str();
    }

    __declspec(dllexport) float GetStarSchwarzschild(Star* obj) {
        return obj ? obj->CalculateSchwarzschildRadius() : 0.0f;
    }

    __declspec(dllexport) bool SaveStarToFile(Star* obj, const char* filename) {
        if (!obj || !filename) return false;
        std::filesystem::create_directories("Database");
        
        // Перевіряємо, чи немає вже об'єкта з такою назвою у файлі, щоб уникнути дублікатів
        if (containsName(filename, obj->getName())) {
            Logger::log(LogType::WARNING, "SaveStarToFile: Duplicate object name found in file. Skipped: " + obj->getName());
            return false;
        }

        std::ofstream file(filename, std::ios::binary | std::ios::app);
        if (file.is_open()) {
            int type = 1; // ID типу Star
            file.write(reinterpret_cast<char*>(&type), sizeof(type));
            obj->writeToStream(file);
            file.close();
            Logger::log(LogType::INFO, "SaveStarToFile: Successfully saved star -> " + obj->getName());
            return static_cast<bool>(file);
        }
        Logger::log(LogType::ERROR, "SaveStarToFile: Could not open output file."); return false;
    }

    __declspec(dllexport) void DeleteStar(Star* obj) {
        delete obj;
    }


    // ==================== PLANET ====================
    __declspec(dllexport) Planet* CreatePlanet(
        const char* name, float mass, float x, float y, float z, double speed,
        float radius, int distFromStar, bool hasAtm, int satellites, int spinSpeed)
    {
        return new Planet(std::string(name), mass, x, y, z, speed, radius, distFromStar, hasAtm, satellites, spinSpeed);
    }

    __declspec(dllexport) const char* GetPlanetInfo(Planet* obj) {
        if (!obj) return "";
        g_lastInfo = obj->ShowInfo();
        return g_lastInfo.c_str();
    }

    __declspec(dllexport) double GetPlanetGravity(Planet* obj) {
        return obj ? obj->CalculateSurfaceGravity() : 0.0;
    }

    __declspec(dllexport) bool SavePlanetToFile(Planet* obj, const char* filename) {
        if (!obj || !filename) return false;
        std::filesystem::create_directories("Database");

        if (containsName(filename, obj->getName())) {
            Logger::log(LogType::WARNING, "SavePlanetToFile: Duplicate object name found in file. Skipped: " + obj->getName());
            return false;
        }

        std::ofstream file(filename, std::ios::binary | std::ios::app);
        if (file.is_open()) {
            int type = 2; // ID типу Planet
            file.write(reinterpret_cast<char*>(&type), sizeof(type));
            obj->writeToStream(file);
            file.close();
            Logger::log(LogType::INFO, "SavePlanetToFile: Successfully saved planet -> " + obj->getName());
            return static_cast<bool>(file);
        }
        Logger::log(LogType::ERROR, "SavePlanetToFile: Could not open output file."); return false;
    }

    __declspec(dllexport) void DeletePlanet(Planet* obj) {
        delete obj;
    }


    // ==================== BLACKHOLE ====================
    __declspec(dllexport) Blackholes* CreateBlackhole(
        const char* name, float mass, float x, float y, float z, double speed,
        float horizonRadius, double spin, float charge)
    {
        return new Blackholes(std::string(name), mass, x, y, z, speed, horizonRadius, spin, charge);
    }

    __declspec(dllexport) const char* GetBlackholeInfo(Blackholes* obj) {
        if (!obj) return "";
        g_lastInfo = obj->ShowInfo();
        return g_lastInfo.c_str();
    }

    __declspec(dllexport) float GetBlackholeSchwarzschild(Blackholes* obj) {
        return obj ? obj->CalculateSchwarzschildRadius() : 0.0f;
    }

    __declspec(dllexport) double GetBlackholeEnergy(Blackholes* obj) {
        return obj ? obj->CalculateAccretionDiskEnergy() : 0.0;
    }

    __declspec(dllexport) bool SaveBlackholeToFile(Blackholes* obj, const char* filename) {
        if (!obj || !filename) return false;
        std::filesystem::create_directories("Database");

        if (containsName(filename, obj->getName())) {
            Logger::log(LogType::WARNING, "SaveBlackholeToFile: Duplicate object name found in file. Skipped: " + obj->getName());
            return false;
        }

        std::ofstream file(filename, std::ios::binary | std::ios::app);
        if (file.is_open()) {
        int type = 13; // Blackhole record with double spin
            file.write(reinterpret_cast<char*>(&type), sizeof(type));
            obj->writeToStream(file);
            file.close();
            Logger::log(LogType::INFO, "SaveBlackholeToFile: Successfully saved blackhole -> " + obj->getName());
            return static_cast<bool>(file);
        }
        Logger::log(LogType::ERROR, "SaveBlackholeToFile: Could not open output file."); return false;
    }

    __declspec(dllexport) void DeleteBlackhole(Blackholes* obj) {
        delete obj;
    }
    
    __declspec(dllexport) void DeleteBlackholes(Blackholes* obj) {
        delete obj;
    }


    // ==================== FILE EXPORT (POLYMORPHIC) ====================
    __declspec(dllexport) void SaveObjectStream(Ifilesereales* obj, const char* filename) {
        if (!obj || !filename) return;
        try {
            std::filesystem::create_directories("Database");
            std::ofstream file(filename, std::ios::binary | std::ios::app);
            if (file.is_open()) {
                obj->writeToStream(file);
                file.close();
            } else {
                Logger::log(LogType::ERROR, "Could not open file for stream saving.");
            }
        } catch (const std::exception& e) {
            Logger::log(LogType::ERROR, "Exception in SaveObjectStream: " + std::string(e.what()));
        }
    }

    __declspec(dllexport) void DeleteObjectFromFileBridge(const char* fileNameOnly, const char* targetName, int type) {
        if (!fileNameOnly || !targetName) return;

        std::string file(fileNameOnly);
        std::string name(targetName);

        switch (type) {
            case 1:
                FW::deleteObjectFromFile<Star>(file, name);
                break;
            case 2:
                FW::deleteObjectFromFile<Planet>(file, name);
                break;
            case 3:
                FW::deleteObjectFromFile<Blackholes>(file, name);
                break;
            default:
                break;
        }
    }

    __declspec(dllexport) bool DeleteObjectFromDatabase(const char* filepath, const char* targetName) {
        if (!filepath || !targetName) return false;
        try {
            const bool removed = deleteNameFromUnifiedFile(filepath, targetName);
            if (removed) Logger::log(LogType::INFO, "DeleteObjectFromDatabase: removed " + std::string(targetName));
            else Logger::log(LogType::WARNING, "DeleteObjectFromDatabase: object not found or database could not be rewritten: " + std::string(targetName));
            return removed;
        } catch (const std::exception& e) {
            Logger::log(LogType::ERROR, "DeleteObjectFromDatabase: " + std::string(e.what()));
            return false;
        }
    }

    // ==================== LOAD ALL OBJECTS FROM SINGLE FILE ====================
    typedef void (*GenericObjectLoadedCallback)(void* objPtr, const char* name, int type);

   __declspec(dllexport) void LoadAllObjectsUnified(const char* filepath, GenericObjectLoadedCallback callback) {
        if (!filepath || !callback || !std::filesystem::exists(filepath)) return;
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) return;

        int index = 0;
        while (file.peek() != EOF && file.good()) {
            int objType = 0;
            file.read(reinterpret_cast<char*>(&objType), sizeof(objType));
            if (file.fail() || file.eof()) {
                break;
            }

            if (objType == 1) {
                Star* temp = new Star();
                temp->readFromStream(file);
                if (file.fail()) { delete temp; break; }
                if (!temp->IsValid()) { Logger::log(LogType::WARNING, "LoadAllObjectsUnified: skipped invalid star record."); delete temp; continue; }
                callback(temp, temp->getName().c_str(), 1);
            }
            else if (objType == 2) {
                Planet* temp = new Planet();
                temp->readFromStream(file);
                if (file.fail()) { delete temp; break; }
                if (!temp->IsValid()) { Logger::log(LogType::WARNING, "LoadAllObjectsUnified: skipped invalid planet record."); delete temp; continue; }
                callback(temp, temp->getName().c_str(), 2);
            }
            else if (objType == 3 || objType == 13) {
                Blackholes* temp = new Blackholes();
                if (objType == 3) temp->readLegacyFromStream(file);
                else temp->readFromStream(file);
                if (file.fail()) { delete temp; break; }
                if (!temp->IsValid()) { Logger::log(LogType::WARNING, "LoadAllObjectsUnified: skipped invalid black hole record."); delete temp; continue; }
                callback(temp, temp->getName().c_str(), 3);
            }
            else {
                break; 
            }
            index++;
        }
        file.close();
    }
}
