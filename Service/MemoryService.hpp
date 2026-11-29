#ifndef MEMORYSERVICE_h
#define MEMORYSERVICE_h

#include <fstream>
#include <iostream>
#include <string>
#include <filesystem>
#include "Logger.hpp"
#include <algorithm> 
#include <vector>

namespace FW{
    //create
    void fileCreate(std::string name){
        std::string fileName = name + ".bin";
        std::filesystem::path dir_path = "../Database";
        std::filesystem::path file_path = dir_path / fileName;
        if (!std::filesystem::exists(dir_path)) {
            std::filesystem::create_directories(dir_path);
            Logger::log(LogType::INFO, "create directory");
        }
        try {
            std::ifstream file;
            file.exceptions(std::ifstream::failbit | std::ifstream::badbit);
            file.open(file_path, std::ios::in | std::ios::binary);
            file.close();
        } 
        catch (const std::ios_base::failure& e) {
            std::ofstream newFile(file_path, std::ios::out | std::ios::binary);
            newFile.close();
        }
    }
     //readAll
    template <class T>
    std::vector<T> readAllObjects(const std::string& fileNameOnly) {
        std::filesystem::path file_path = std::filesystem::path("../Database") / (fileNameOnly + ".bin");

        if (!std::filesystem::exists(file_path)) {
            std::string err = "File not found: " + file_path.string();
            Logger::log(LogType::ERROR, err);
        }

        std::ifstream file(file_path, std::ios::in | std::ios::binary);
        if (!file.is_open()) {
            std::string err = "Could not open file: " + file_path.string();
            Logger::log(LogType::ERROR, err);
        }

        std::vector<T> objects;
        while (file.peek() != EOF) {
            T obj;
            obj.readFromStream(file);
            if (file.fail()) {
                break; 
            }
            objects.push_back(obj);
        }
        file.close();
        return objects;
    }

    template <class T>
    bool isObjectExists(const std::string& fileNameOnly, const std::string& targetName) {
        std::vector<T> objects = readAllObjects<T>(fileNameOnly);
        for (const auto& obj : objects) {
            if (obj.getName() == targetName) {
                return true; // Вже існує
            }
        }
        return false;
    }
    //input
    template <class T>
    void fileInput(T& obj, std::string name){
        fileCreate(name);
        std::string fileName = name + ".bin";
        std::filesystem::path dir_path = "../Database";
        std::filesystem::path file_path = dir_path / fileName;
        std::ofstream file(file_path, std::ios::out | std::ios::binary | std::ios::app);
        if(file.is_open()){
            if(isObjectExists<T>(fileName, obj.getName())){
                Logger::log(LogType::ERROR, "obj is yes");
                return;
            }
            Logger::log(LogType::INFO, "inpur to file");
            obj.writeToStream(file); 
            file.close();
        }
    }
    //read
    template <class T>
    T readFile(const std::string& name) {
        std::string fileName = name + ".bin";
        std::filesystem::path dir_path = "../Database";
        std::filesystem::path file_path = dir_path / fileName;
        if (!std::filesystem::exists(file_path)) Logger::log(LogType::ERROR,  "File not found: " + file_path.string());
        std::ifstream file(file_path, std::ios::in | std::ios::binary);
        if (!file.is_open())  Logger::log(LogType::ERROR, "Could not open file: " + file_path.string());
        T obj; 
        obj.readFromStream(file); 
        file.close();
        return obj; 
    }

    //search
    template <class T>
    T findObjectInFile(const std::string& fileNameOnly, const std::string& targetName) {
        std::vector<T> objects = readAllObjects<T>(fileNameOnly);

        for (const auto& obj : objects) {
            if (obj.getName() == targetName) {
                Logger::log(LogType::INFO, "Object '" + targetName + "' found in " + fileNameOnly + ".bin");
                return obj;
            }
        }

        std::string err = "Object '" + targetName + "' not found in " + fileNameOnly + ".bin";
        Logger::log(LogType::WARNING, err);
    }

    //remove
    template <class T>
    void rewriteObjectInFile(const std::string& fileNameOnly, const std::string& targetName, const T& newObj) {
        std::vector<T> objects = readAllObjects<T>(fileNameOnly);
        bool isFound = false;
        for (auto& obj : objects) {
            if (obj.getName() == targetName) {
                obj = newObj; 
                isFound = true;
                break;
            }
        }

        if (!isFound) {
            std::string err = "Cannot rewrite: Object '" + targetName + "' not found in " + fileNameOnly + ".bin";
            Logger::log(LogType::ERROR, err);
        }

        std::filesystem::path file_path = std::filesystem::path("../Database") / (fileNameOnly + ".bin");
        std::ofstream outFile(file_path, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!outFile.is_open()) {
            std::string err = "Could not open file for rewrite: " + file_path.string();
            Logger::log(LogType::ERROR, err);
        }

        for (const auto& obj : objects) {
            obj.writeToStream(outFile);
        }

        outFile.close();
        Logger::log(LogType::INFO, "Successfully rewritten object '" + targetName + "' in " + fileNameOnly + ".bin");
    }

    //delete
    template <class T>
    void deleteObjectFromFile(const std::string& fileNameOnly, const std::string& targetName) {
        std::vector<T> objects = readAllObjects<T>(fileNameOnly);
        auto it = std::remove_if(objects.begin(), objects.end(), [&targetName](const T& obj) {
            return obj.getName() == targetName;
        });
        if (it == objects.end()) {
            std::string err = "Cannot delete: Object '" + targetName + "' not found in " + fileNameOnly + ".bin";
            Logger::log(LogType::WARNING, err);
        }
        objects.erase(it, objects.end());
        std::filesystem::path file_path = std::filesystem::path("../Data_Base") / (fileNameOnly + ".bin");
        std::ofstream outFile(file_path, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!outFile.is_open()) {
            std::string err = "Could not open file after deletion: " + file_path.string();
            Logger::log(LogType::ERROR, err);
        }

        for (const auto& obj : objects) {
            obj.writeToStream(outFile);
        }

        outFile.close();
        Logger::log(LogType::INFO, "Successfully deleted object '" + targetName + "' from " + fileNameOnly + ".bin");
    }

}

#endif //MEMORYSERVICE_h