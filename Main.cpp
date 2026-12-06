#include <iostream>
#include <memory>
#include <string>
#include <fstream>
#include <windows.h>

#include "CommandCenter.h"
#include "EnergySystem.h"
#include "EnvironmentSystem.h"
#include "StationMediator.h"
#include "StationFacade.h"
#include "LoggingProxy.h"

#include "ActivateHandler.h"
#include "DeactivateHandler.h"
#include "MoveHandler.h"
#include "RepairHandler.h"
#include "EnergyHandler.h"
#include "ResearchHandler.h"
#include "BuildHandler.h"
#include "StatusHandler.h"
#include "HelpHandler.h"
#include "ExitHandler.h"
#include "SetLoggerHandler.h"
#include "SetFormatHandler.h"
#include "SaveStationHandler.h"
#include "LoadStationHandler.h"

void printSeparator(const std::string& title) {
    std::cout << "\n========== " << title << " ==========\n";
}

void damageFile(const std::string& filename) {
    std::fstream file(filename, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        std::cout << "[TEST] Не удалось открыть файл для повреждения: " << filename << "\n";
        return;
    }

    file.seekp(40);
    char bad = 'X';
    file.write(&bad, 1);
    file.close();
    std::cout << "[TEST] Файл " << filename << " намеренно повреждён (изменён 1 байт)\n";
}

int main() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    setlocale(LC_ALL, "RU");

    auto center = std::make_shared<CommandCenter>(20);
    auto energySys = std::make_shared<EnergySystem>(1000.0);
    auto envSys = std::make_shared<EnvironmentSystem>();

    auto mediator = std::make_shared<StationMediator>();
    mediator->setCommandCenter(center);
    mediator->setEnergySystem(energySys);
    mediator->setEnvironmentSystem(envSys);
    center->setMediator(mediator);

    auto logger = std::make_shared<LoggingProxy>();
    LoggingProxy::setInstance(logger.get());

    auto facade = std::make_shared<StationFacade>(mediator, logger);

    auto activateHandler = std::make_shared<ActivateHandler>(facade);
    auto deactivateHandler = std::make_shared<DeactivateHandler>(facade);
    auto moveHandler = std::make_shared<MoveHandler>(facade);
    auto repairHandler = std::make_shared<RepairHandler>(facade);
    auto energyHandler = std::make_shared<EnergyHandler>(facade);
    auto researchHandler = std::make_shared<ResearchHandler>(facade);
    auto buildHandler = std::make_shared<BuildHandler>(facade);
    auto statusHandler = std::make_shared<StatusHandler>(facade);
    auto saveHandler = std::make_shared<SaveStationHandler>(facade);
    auto loadHandler = std::make_shared<LoadStationHandler>(facade);
    auto setLoggerHandler = std::make_shared<SetLoggerHandler>(facade);
    auto setFormatHandler = std::make_shared<SetFormatHandler>(facade);
    auto helpHandler = std::make_shared<HelpHandler>(facade);
    auto exitHandler = std::make_shared<ExitHandler>(facade);

    activateHandler->setNext(deactivateHandler);
    deactivateHandler->setNext(moveHandler);
    moveHandler->setNext(repairHandler);
    repairHandler->setNext(energyHandler);
    energyHandler->setNext(researchHandler);
    researchHandler->setNext(buildHandler);
    buildHandler->setNext(statusHandler);
    statusHandler->setNext(saveHandler);
    saveHandler->setNext(loadHandler);
    loadHandler->setNext(setLoggerHandler);
    setLoggerHandler->setNext(setFormatHandler);
    setFormatHandler->setNext(helpHandler);
    helpHandler->setNext(exitHandler);

    facade->setHandlerChain(activateHandler);

    std::cout << "=== Система управления станцией (Лабораторная 5 - Сериализация / Memento) ===\n";
    std::cout << "Введите help для списка команд\n";



    printSeparator("СЦЕНАРИЙ 1: Сохранение текущего состояния");

    facade->processInput("set_logger console");
    facade->processInput("set_format text");

    facade->processInput("build solar \"Солнечная панель-1\"");
    facade->processInput("build biology \"Биолаборатория-1\"");
    facade->processInput("activate 0");
    facade->processInput("activate 1");
    facade->processInput("energy 0 10");
    facade->processInput("status");

    facade->processInput("save station1.sav");
    std::cout << ">>> Состояние сохранено в station1.sav\n";



    printSeparator("СЦЕНАРИЙ 2: Загрузка сохранённого состояния");

    std::cout << ">>> Сейчас изменим состояние станции (добавим ещё модуль)...\n";
    facade->processInput("build crew \"Жилой отсек\"");
    facade->processInput("status");

    std::cout << ">>> Загружаем station1.sav (состояние должно откатиться)...\n";
    facade->processInput("load station1.sav");
    facade->processInput("status");
    std::cout << ">>> Проверьте: должно быть 2 модуля (как в момент сохранения)\n";



    printSeparator("СЦЕНАРИЙ 3: Загрузка повреждённого файла");

    std::cout << ">>> Создаём копию файла и повреждаем её...\n";
    {
        std::ifstream src("station1.sav", std::ios::binary);
        std::ofstream dst("station1_damaged.sav", std::ios::binary);
        if (src && dst) {
            dst << src.rdbuf();
        }
    }
    damageFile("station1_damaged.sav");

    std::cout << ">>> Пытаемся загрузить повреждённый файл...\n";
    facade->processInput("load station1_damaged.sav");
    std::cout << ">>> Ожидается сообщение об ошибке валидации. Текущее состояние станции НЕ должно измениться.\n";
    facade->processInput("status");



    printSeparator("СЦЕНАРИЙ 4: Сохранение во время активной работы");

    facade->processInput("repair 0");
    facade->processInput("research 1");
    facade->processInput("status");

    std::cout << ">>> Сохраняем промежуточное состояние...\n";
    facade->processInput("save mid.sav");

    std::cout << ">>> Продолжаем работу (ещё один модуль)...\n";

    ////////////////////////////////////////////////

    facade->processInput("build medical \"Медблок\"");

    ////////////////////////////////////////////////
    facade->processInput("activate 2");
    facade->processInput("status");

    std::cout << ">>> Загружаем mid.sav (состояние должно вернуться к моменту сохранения)...\n";
    facade->processInput("load mid.sav");
    facade->processInput("status");
    std::cout << ">>> Проверьте: модуль \"Медблок\" должен исчезнуть, состояние — как в mid.sav\n";



    printSeparator("Интерактивный режим");
    std::cout << "Доступны команды: build, activate, deactivate, move, repair, energy,\n";
    std::cout << "research, status, save <file>, load <file>, set_logger, set_format, help, exit\n\n";

    std::string input;
    while (true) {
        std::cout << "> ";
        std::getline(std::cin, input);

        if (input == "exit") {
            break;
        }
        if (!input.empty()) {
            facade->processInput(input);
        }
    }

    std::cout << "\nЗавершение работы программы.\n";
    return 0;
}