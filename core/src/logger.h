#pragma once

#include <format>
#include <functional>
#include <memory>
#include <string>

class Script;

namespace Logger {
enum class LogLevel {
    INFO,
    DEBUG,
    TRACE,
    WARNING,
    ERROR,
    FATAL_ERROR,
};

struct ScriptSource {
    std::shared_ptr<Script> script;
    int line;
};

typedef std::function<void(LogLevel logLevel, std::string message,
                           ScriptSource source)>
            LogListener;

extern std::string currentLogDir;

void init();
void initTest(std::stringstream* out); // Testing only!
void finish();
void addLogListener(LogListener);
void resetLogListeners(); // Testing only!

void log(std::string message, LogLevel logLevel, ScriptSource source = {});
inline void info(std::string message) { log(message, LogLevel::INFO); }
inline void debug(std::string message) { log(message, LogLevel::DEBUG); }
inline void warning(std::string message) { log(message, LogLevel::WARNING); }
inline void error(std::string message) { log(message, LogLevel::ERROR); }
inline void fatalError(std::string message) {
    log(message, LogLevel::FATAL_ERROR);
}
inline void trace(std::string message) { log(message, LogLevel::TRACE); };

}; // namespace Logger

// Variadic formatted log functions

namespace Logger {
template <typename... _Args>
    requires(sizeof...(_Args) > 0)
inline void log(std::format_string<const _Args&...> format, LogLevel logLevel,
                ScriptSource source = {}, const _Args&... args) {
    log(std::format(format, args...), logLevel, source);
}
template <typename... _Args>
    requires(sizeof...(_Args) > 0)
inline void info(std::format_string<const _Args&...> format,
                 const _Args&... args) {
    info(std::format(format, args...));
}
template <typename... _Args>
    requires(sizeof...(_Args) > 0)
inline void debug(std::format_string<const _Args&...> format,
                  const _Args&... args) {
    debug(std::format(format, args...));
}
template <typename... _Args>
    requires(sizeof...(_Args) > 0)
inline void warning(std::format_string<const _Args&...> format,
                    const _Args&... args) {
    warning(std::format(format, args...));
}
template <typename... _Args>
    requires(sizeof...(_Args) > 0)
inline void error(std::format_string<const _Args&...> format,
                  const _Args&... args) {
    error(std::format(format, args...));
}
template <typename... _Args>
    requires(sizeof...(_Args) > 0)
inline void fatalError(std::format_string<const _Args&...> format,
                       const _Args&... args) {
    fatalError(std::format(format, args...));
}
}; // namespace Logger