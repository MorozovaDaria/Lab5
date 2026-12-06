#include "HelpHandler.h"
#include "StationFacade.h"
#include <iostream>
#include <string>

HelpHandler::HelpHandler(std::shared_ptr<StationFacade> facade) : Handler(facade) {

}

bool HelpHandler::handle(const std::string& cmd) {
    if (cmd == "help") {
        std::cout << "ƒоступные команды:" << std::endl;
        std::cout << "  activate <индекс>            - включить модуль" << std::endl;
        std::cout << "  deactivate <индекс>          - выключить модуль" << std::endl;
        std::cout << "  move <индекс> <новый_индекс> - переместить модуль" << std::endl;
        std::cout << "  repair <индекс>              - отремонтировать модуль" << std::endl;
        std::cout << "  energy <индекс> <процент>    - распределить энергию" << std::endl;
        std::cout << "  research <индекс>            - запустить исследование" << std::endl;
        std::cout << "  build <тип> \"им€\"           - построить модуль" << std::endl;
        std::cout << "  status [индекс]              - показать статус" << std::endl;
        std::cout << "  help                         - показать эту справку" << std::endl;
        std::cout << "  set_logger <console|file|null> [им€_файла] - сменить логгер" << std::endl;
        std::cout << "  set_format <text|json|csv>   - сменить формат логов" << std::endl;
        std::cout << "  save <им€_файла>             - сохранить состо€ние станции" << std::endl;
        std::cout << "  load <им€_файла>             - загрузить состо€ние станции" << std::endl;
        std::cout << "  exit                         - выход" << std::endl;

        return true;
    }

    return next_ ? next_->handle(cmd) : false;
}