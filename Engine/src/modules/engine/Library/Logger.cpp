//
// Created by cmorg on 6/30/2026.
//

#include "Logger.h"

#include <filesystem>

#include "FileHandler.h"
#include "../Core/Platform.h"
#include "src/defines.h"
#include "src/modules/engine/Core/MasterConsole.h"

FileHandler* Logger::logFile = nullptr;

void Logger::appendLog(const String &message) {
    const unsigned long length = message.getSizeInBytes();
    ULong written = 0;
    if (!logFile) return;
    if (!logFile->write(length, message.getAsCharString(), written)) {
        logError("Failed to write log to file!");
    }
}

bool Logger::initializeFile(FileHandler& fileHandler) {
    logFile = &fileHandler;

    if (!logFile->exists("Logs")) {
        std::filesystem::create_directory("Logs");
    }

    if (!logFile->openFile("Logs/log.txt", WRITE, false)) {
        logError("Failed to open log file!");
        return false;
    }

    return true;
}

void Logger::cleanup() {
    logFile->closeFile();
    logFile = nullptr;
}

void Logger::log(const LogLevel level, const String &message) {
    const String levelString[5] = {"[FATAL]: ", "[SEVERE]: ", "[WARN]: ", "[INFO]: ", "[DEBUG]: "};

    //Send all logs to the console as well
    MasterConsole* console = SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE);
    if (!console) {
        //If ran before console is created, use stdlog.
        stdLog(level, message.getAsCharString());
        return;
    }

    console->writeLine(level, message);

    if (level < WARN) {
        Platform::printConsoleError((levelString[level] + message + "\n").getAsCharString(), level);
    } else {
        Platform::printConsoleMessage((levelString[level] + message + "\n").getAsCharString(), level);
    }

    appendLog(levelString[level] + message + "\n");
}

void Logger::stdLog(const LogLevel level, const std::string &message) {
    const std::string levelString[5] = {"[FATAL]: ", "[SEVERE]: ", "[WARN]: ", "[INFO]: ", "[DEBUG]: "};

    if (level < WARN) {
        Platform::printConsoleError((levelString[level] + message + '\n').c_str(), level);
    } else {
        Platform::printConsoleMessage((levelString[level] + message + '\n').c_str(), level);
    }
}

void Logger::logDebug(const String &message) {
    if constexpr (ENABLE_DEBUG_LOGGING == 1) {
        log(DEBUG, message);
    }
}
