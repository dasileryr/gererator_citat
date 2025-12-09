#include "quote_server.h"
#include <iostream>
#include <string>

int main() {
    std::cout << "=== Генератор цитат - Сервер ===" << std::endl;
    
    QuoteServer server(8080, "server.log");
    
    if (!server.start()) {
        std::cerr << "Не удалось запустить сервер" << std::endl;
        return 1;
    }
    
    std::cout << "Сервер работает. Нажмите Enter для остановки..." << std::endl;
    std::cin.get();
    
    server.stop();
    std::cout << "Сервер остановлен." << std::endl;
    
    return 0;
}

