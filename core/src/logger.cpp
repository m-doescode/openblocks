#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "logger.h"
#include "platform.h"

static std::ofstream logStream;
static std::vector<Logger::LogListener> logListeners;
std::string Logger::currentLogDir = "NULL";
static std::stringstream* rawOutputBuffer = nullptr;

static std::string logsDirectory() { return platform::userDataDirectory() + "/logs"; }

void Logger::init() {
    std::filesystem::create_directories(logsDirectory());

    const auto now = std::chrono::system_clock::now();
    const auto nows = std::chrono::floor<std::chrono::seconds>(now);

    std::string fileName = std::format("log_{0:%Y%m%d}_{0:%H%M%S}.txt", nows);

    logStream = std::ofstream(
                currentLogDir = (logsDirectory() + "/" + fileName));
    Logger::debug("Logger initialized");
}

// Initializes the logger in a "void" mode for testing.
// It is not necessary to call Logger::finish
void Logger::initTest(std::stringstream* outputBuffer) {
    rawOutputBuffer = outputBuffer;
}

void Logger::finish() {
    Logger::debug("Closing logger...");
    logStream.close();
}

void Logger::log(std::string message, Logger::LogLevel logLevel,
                 ScriptSource source) {
    std::string logLevelStr = logLevel == Logger::LogLevel::INFO      ? "INFO"
                              : logLevel == Logger::LogLevel::DEBUG   ? "DEBUG"
                              : logLevel == Logger::LogLevel::TRACE   ? "TRACE"
                              : logLevel == Logger::LogLevel::WARNING ? "WARN"
                              : logLevel == Logger::LogLevel::ERROR   ? "ERROR"
                              : logLevel == Logger::LogLevel::FATAL_ERROR
                                          ? "FATAL"
                                          : "?";

    const auto now = std::chrono::system_clock::now();

    std::string formattedLogLine = std::format("[{:%Y-%m-%d %X}] [{}] {}", now,
                                               logLevelStr, message);

    logStream << formattedLogLine << std::endl;
    std::cerr << formattedLogLine << std::endl;
    if (rawOutputBuffer != nullptr)
        *rawOutputBuffer << logLevelStr << ": " << message << std::endl;

    for (Logger::LogListener listener : logListeners) {
        listener(logLevel, message, source);
    }

    if (logLevel == Logger::LogLevel::FATAL_ERROR) {
        platform::displayErrorMessage(message);
    }
}

void Logger::addLogListener(Logger::LogListener listener) {
    logListeners.push_back(listener);
}

void Logger::resetLogListeners() { logListeners.clear(); }