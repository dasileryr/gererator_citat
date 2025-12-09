#ifndef UI_CONSOLE_H
#define UI_CONSOLE_H

#include "../common/network_client.h"
#include <memory>
#include <string>

// Консольный интерфейс пользователя
class ConsoleUI {
private:
    std::unique_ptr<NetworkClient> networkClient_;
    bool running_;
    
    void onQuoteReceived(const std::string& quote);
    void onError(const std::string& error);
    void printMenu();
    
public:
    ConsoleUI();
    ~ConsoleUI();
    
    void run();
};

#endif // UI_CONSOLE_H

