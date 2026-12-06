#include "StationLoader.h"
#include "FileValidator.h"
#include "ChecksumUtil.h"
#include "LoggingProxy.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

StationMemento StationLoader::load(const std::string& filename) {
    StationMemento empty;

    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        LoggingProxy::log("LOAD", "Не удалось открыть файл: " + filename);
        return empty;
    }

    std::string signature;
    std::getline(file, signature);
    if (!signature.empty() && signature.back() == '\r') signature.pop_back();
    if (signature != "STATION_SAVE_V1") {
        LoggingProxy::log("LOAD", "Неверная сигнатура файла");
        return empty;
    }

    std::string versionLine;
    std::getline(file, versionLine);
    if (!versionLine.empty() && versionLine.back() == '\r') versionLine.pop_back();
    std::istringstream viss(versionLine);
    std::string vkey;
    int version = 0;
    if (!(viss >> vkey >> version) || vkey != "VERSION" || version != 1) {
        LoggingProxy::log("LOAD", "Неверная или неподдерживаемая версия");
        return empty;
    }

    std::string checksumLine;
    std::getline(file, checksumLine);
    if (!checksumLine.empty() && checksumLine.back() == '\r') checksumLine.pop_back();
    std::istringstream ciss(checksumLine);
    std::string ckey;
    unsigned int fileChecksum = 0;
    if (!(ciss >> ckey >> fileChecksum) || ckey != "CHECKSUM") {
        LoggingProxy::log("LOAD", "Отсутствует контрольная сумма");
        return empty;
    }

    std::ostringstream bodyStream;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        bodyStream << line << "\n";
    }
    std::string body = bodyStream.str();

    unsigned int calculated = ChecksumUtil::calculate(body);
    if (calculated != fileChecksum) {
        LoggingProxy::log("LOAD", "Контрольная сумма не совпадает — файл повреждён");
        return empty;
    }

    StationMemento memento;
    memento.setVersion(1);
    memento.setChecksum(fileChecksum);

    std::istringstream bodyIn(body);
    std::vector<ModuleData> modules;
    ResourcesData resources;
    StationStateData state;
    EnvironmentData env;
    std::vector<ActiveEventData> events;

    try {
        while (std::getline(bodyIn, line)) {
            if (line.empty()) continue;

            if (line.rfind("MODULES ", 0) == 0) {
                int count = std::stoi(line.substr(8));
                for (int i = 0; i < count; ++i) {
                    std::string modLine;
                    std::getline(bodyIn, modLine);
                    std::istringstream ms(modLine);
                    ModuleData md;
                    std::string token;
                    std::getline(ms, md.type, '|');
                    std::getline(ms, token, '|'); md.id = std::stoi(token);
                    std::getline(ms, md.name, '|');
                    std::getline(ms, token, '|'); md.durability = std::stoi(token);
                    std::getline(ms, token, '|'); md.isActive = (std::stoi(token) != 0);
                    std::getline(ms, token, '|'); md.position = std::stoi(token);
                    std::getline(ms, token, '|'); md.effectiveness = std::stoi(token);
                    std::getline(ms, token, '|'); md.energyConsumption = std::stoi(token);
                    std::getline(ms, token, '|'); md.capacity = std::stoi(token);
                    modules.push_back(md);
                }
            }
            else if (line == "RESOURCES") {
                std::string resLine;
                std::getline(bodyIn, resLine);
                std::istringstream rs(resLine);
                std::string token;
                std::getline(rs, token, '|'); resources.energy = std::stod(token);
                std::getline(rs, token, '|'); resources.oxygen = std::stod(token);
                std::getline(rs, token, '|'); resources.safetyLevel = std::stoi(token);
            }
            else if (line == "STATE") {
                std::string stLine;
                std::getline(bodyIn, stLine);
                std::istringstream ss(stLine);
                std::string token;
                std::getline(ss, token, '|'); state.maxModules = std::stoul(token);
                std::getline(ss, token, '|'); state.currentModules = std::stoul(token);
                std::getline(ss, state.environmentType, '|');
                std::getline(ss, state.saveTimestamp, '|');
            }
            else if (line == "ENVIRONMENT") {
                std::string envLine;
                std::getline(bodyIn, envLine);
                std::istringstream es(envLine);
                std::string token;
                std::getline(es, env.type, '|');
                std::getline(es, token, '|'); env.hazardLevel = std::stoi(token);
            }
            else if (line.rfind("EVENTS ", 0) == 0) {
                int count = std::stoi(line.substr(7));
                for (int i = 0; i < count; ++i) {
                    std::string evLine;
                    std::getline(bodyIn, evLine);
                }
            }
            else if (line == "END") {
                break;
            }
        }
    }
    catch (...) {
        LoggingProxy::log("LOAD", "Ошибка парсинга файла");
        return empty;
    }

    memento.setModules(modules);
    memento.setResources(resources);
    memento.setState(state);
    memento.setEnvironment(env);
    memento.setActiveEvents(events);

    LoggingProxy::log("LOAD", "Файл успешно прочитан и провалидирован: " + filename);
    return memento;
}