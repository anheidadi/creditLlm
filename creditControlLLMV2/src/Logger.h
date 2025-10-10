//
// Created by 87293 on 2025/8/13.
//

#ifndef CREDITCONTROLLLM_LOGGER_H
#define CREDITCONTROLLLM_LOGGER_H
#include "includeHeader.h"
class Logger {
public:
    enum Level { INFO, WARNING, ERROR };

    Logger(const std::string& filename);
    ~Logger();

    void log(Level level, const std::string& message);

private:
    std::ofstream logFile;
    std::string logFileName;

    std::string getCurrentTime();
    std::string getLevelString(Level level);
    std::string formatLogMessage(Level level, const std::string& message);
    void outputToConsole(const std::string& message);
    void outputToFile(const std::string& message);
};

#endif //CREDITCONTROLLLM_LOGGER_H
