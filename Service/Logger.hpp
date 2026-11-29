#ifndef LOGGER_H
#define LOGGER_H
#include <iostream>
#include <fstream>
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <filesystem> 

namespace fs = std::filesystem;

enum class LogType {
    INFO,
    WARNING,
    ERROR
};

class Logger {
private:
    static inline std::ofstream _logFile;
    static inline bool _isReady = false;
    
    // Вказуємо папку та ім'я файлу
    static inline const fs::path _logPath = "logs/simulation.log";
    static inline const long long _threeDaysSec = 3 * 24 * 60 * 60; // 259200 секунд

    static std::string getFormattedTime() {
        std::time_t now = std::time(nullptr);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&now), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    static void prepareFile() {
        // 1. Автоматично створюємо папку (і підпапки, якщо треба)
        if (_logPath.has_parent_path()) {
            fs::create_directories(_logPath.parent_path());
        }

        std::time_t now = std::time(nullptr);
        bool needClear = true;

        // 2. Перевіряємо, чи існує файл і скільки йому днів
        std::ifstream inFile(_logPath);
        if (inFile.is_open()) {
            std::string firstLine;
            if (std::getline(inFile, firstLine)) {
                if (firstLine.rfind("CREATED:", 0) == 0) {
                    try {
                        long long createdTime = std::stoll(firstLine.substr(8));
                        if ((now - createdTime) < _threeDaysSec) {
                            needClear = false;
                        }
                    } catch (...) {
                        needClear = true;
                    }
                }
            }
            inFile.close();
        }

        // 3. Відкриваємо файл у потрібному режимі
        if (needClear) {
            _logFile.open(_logPath, std::ios::trunc);
            if (_logFile.is_open()) {
                _logFile << "CREATED:" << now << "\n";
            }
        } else {
            _logFile.open(_logPath, std::ios::app);
        }

        _isReady = true;
    }

public:
    Logger() = delete;

    // Єдиний метод для виклику з будь-якого класу
    static void log(LogType type, const std::string& message) {
        if (!_isReady) {
            prepareFile();
        }

        std::string levelStr;
        switch (type) {
            case LogType::INFO:    levelStr = "INFO"; break;
            case LogType::WARNING: levelStr = "WARNING"; break;
            case LogType::ERROR:   levelStr = "ERROR"; break;
        }

        std::string entry = "[" + getFormattedTime() + "] [" + levelStr + "] " + message;

        std::cout << entry << '\n'; // Вивід у консоль

        if (_logFile.is_open()) {
            _logFile << entry << '\n';
            _logFile.flush();
        }
    }
};
#endif //LOGGER_H