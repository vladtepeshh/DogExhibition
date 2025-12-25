#ifndef LOGGER_H
#define LOGGER_H

#include "spdlog/spdlog.h"
#include "spdlog/sinks/basic_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/sinks/rotating_file_sink.h"
#include <memory>
#include <string>

class Logger {
public:
    static Logger& getInstance();

    void initialize(const std::string& logDir = "logs");
    void setLevel(const std::string& level);

    void disable();
    void enable();
    bool isEnabled() const noexcept;

    void setOutputMode(bool toConsole, bool toFile);
    void enableConsoleOutput(bool enable);
    void enableFileOutput(bool enable);

//    void setMaxFileSize(size_t maxSizeMB);
    void cleanOldLogs(int keepDays = 7);

    template<typename... Args>
    void trace(const char* fmt, const Args&... args) {
        if (enabled_ && logger_) {
            logger_->trace(fmt, args...);
        }
    }

    template<typename... Args>
    void debug(const char* fmt, const Args&...  args) {
        if (enabled_ && logger_) {
            logger_->debug(fmt, args... );
        }
    }

    template<typename... Args>
    void info(const char* fmt, const Args&... args) {
        if (enabled_ && logger_) {
            logger_->info(fmt, args...);
        }
    }

    template<typename... Args>
    void warn(const char* fmt, const Args&... args) {
        if (enabled_ && logger_) {
            logger_->warn(fmt, args...);
        }
    }

    template<typename... Args>
    void error(const char* fmt, const Args&... args) {
        if (enabled_ && logger_) {
            logger_->error(fmt, args...);
        }
    }

    template<typename...  Args>
    void critical(const char* fmt, const Args&... args) {
        if (enabled_ && logger_) {
            logger_->critical(fmt, args...);
        }
    }

    template<typename... Args>
    void traceWithLocation(const char* file, int line, const char* func,
                           const char* fmt, const Args&... args) {
        if (enabled_ && logger_) {
            logger_->trace("[{}:{} in {}] {}", file, line, func, fmt::format(fmt, args...));
        }
    }

    template<typename...  Args>
//    void errorWithException(const char* fmt, const std::exception& e, const Args&...  args) {
//        if (enabled_ && logger_) {
//            logger_->error("{} - Exception:  {} (what: {})",
//                           fmt::format(fmt, args...), typeid(e).name(), e.what());
//        }
//    }

    void flush();

private:
    static constexpr size_t DEFAULT_MAX_FILE_SIZE_MB = 10;
    static constexpr size_t MAX_LOG_FILES = 3;
    static constexpr int DEFAULT_KEEP_DAYS = 7;

    bool enabled_ = true;
    bool consoleEnabled_ = false;
    bool fileEnabled_ = true;
    size_t maxFileSizeMB_ = DEFAULT_MAX_FILE_SIZE_MB;

    spdlog::level:: level_enum prevLevel_ = spdlog::level::info;
    spdlog::level:: level_enum currentLevel_ = spdlog::level::info;

    std::string logDir_;

    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::shared_ptr<spdlog::logger> logger_;
    std::shared_ptr<spdlog::sinks:: stdout_color_sink_mt> consoleSink_;
    std::shared_ptr<spdlog::sinks::rotating_file_sink_mt> fileSink_;

    void setupSinks();
    void updateSinks();
    spdlog::level:: level_enum stringToLevel(const std::string& level);
};

#define LOG_TRACE(...) Logger::getInstance().trace(__VA_ARGS__)
#define LOG_DEBUG(...) Logger::getInstance().debug(__VA_ARGS__)
#define LOG_INFO(...) Logger::getInstance().info(__VA_ARGS__)
#define LOG_WARN(...) Logger::getInstance().warn(__VA_ARGS__)
#define LOG_ERROR(...) Logger::getInstance().error(__VA_ARGS__)
#define LOG_CRITICAL(...) Logger::getInstance().critical(__VA_ARGS__)

#define LOG_TRACE_LOC(...) Logger::getInstance().traceWithLocation(__FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)
#define LOG_DEBUG_LOC(...) Logger::getInstance().traceWithLocation(__FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)

#endif // LOGGER_H