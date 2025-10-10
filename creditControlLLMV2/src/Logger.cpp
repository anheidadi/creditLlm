//
// Created by 87293 on 2025/8/13.
//

#include "Logger.h"
bool fileExists(const std::string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}
void createFileWithPermissions(const std::string& filename) {
    int fd = open(filename.c_str(),   O_WRONLY | O_CREAT | O_TRUNC, S_IRWXU | S_IRWXG | S_IRWXO);
    if (fd != -1) {
        close(fd);
        std::cout << "File created successfully with full permissions." << std::endl;
    } else {
        std::cout << "error file create" << std::endl;
    }
}
Logger::Logger(const std::string& filename) : logFileName(filename), logFile(filename, std::ios::app) {
    if (!fileExists(filename)){

        createFileWithPermissions(filename);
    }
}

Logger::~Logger() {
    if (logFile.is_open()) {
        logFile.close();
    }
}

void Logger::log(Level level, const std::string& message) {
    std::string logMessage = formatLogMessage(level, message);
//    outputToConsole(logMessage);
    outputToFile(logMessage);
}

std::string Logger::getCurrentTime() {
    std::time_t now = std::time(nullptr);
    char buf[100];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    return buf;
}

std::string Logger::getLevelString(Level level) {
    switch (level) {
        case INFO: return "INFO";
        case WARNING: return "WARNING";
        case ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

std::string Logger::formatLogMessage(Level level, const std::string& message) {
    return getCurrentTime() + " [" + getLevelString(level) + "] " + message;
}

void Logger::outputToConsole(const std::string& message) {
    std::cout << message << std::endl;
}

void Logger::outputToFile(const std::string& message) {
    if (!logFile.is_open()) {
        logFile.open(logFileName, std::ios::app);
    }

    if (logFile.is_open()) {
        logFile << message << std::endl;
    } else {
        std::cerr << "Failed to open log file: " << logFileName << std::endl;
    }
}