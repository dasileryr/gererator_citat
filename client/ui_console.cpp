#include "ui_console.h"
#include "../common/network_client_impl.h"
#include <iostream>
#include <string>

ConsoleUI::ConsoleUI() : running_(false) {
    networkClient_ = std::make_unique<NetworkClientImpl>();
    
    // Устанавливаем callbacks
    networkClient_->setQuoteCallback([this](const std::string& quote) {
        onQuoteReceived(quote);
    });
    
    networkClient_->setErrorCallback([this](const std::string& error) {
        onError(error);
    });
}

ConsoleUI::~ConsoleUI() {
    if (networkClient_) {
        networkClient_->disconnect();
    }
}

void ConsoleUI::run() {
    std::cout << "=== Генератор цитат - Клиент ===" << std::endl;
    
    std::string host;
    std::cout << "Введите адрес сервера (по умолчанию localhost): ";
    std::getline(std::cin, host);
    if (host.empty()) {
        host = "localhost";
    }
    
    int port = 8080;
    std::cout << "Введите порт (по умолчанию 8080): ";
    std::string portStr;
    std::getline(std::cin, portStr);
    if (!portStr.empty()) {
        port = std::stoi(portStr);
    }
    
    if (!networkClient_->connect(host, port)) {
        std::cerr << "Не удалось подключиться к серверу" << std::endl;
        return;
    }
    
    std::cout << "Подключено к серверу " << host << ":" << port << std::endl;
    std::cout << std::endl;
    
    running_ = true;
    
    while (running_ && networkClient_->isConnected()) {
        printMenu();
        
        std::string choice;
        std::getline(std::cin, choice);
        
        if (choice == "1") {
            if (networkClient_->requestQuote()) {
                std::cout << "Запрос отправлен, ожидайте цитату..." << std::endl;
            }
        } else if (choice == "2") {
            networkClient_->disconnect();
            running_ = false;
            std::cout << "Отключено от сервера." << std::endl;
        } else if (choice == "3") {
            running_ = false;
            networkClient_->disconnect();
        } else {
            std::cout << "Неверный выбор. Попробуйте снова." << std::endl;
        }
    }
}

void ConsoleUI::printMenu() {
    std::cout << "\n--- Меню ---" << std::endl;
    std::cout << "1. Получить цитату" << std::endl;
    std::cout << "2. Отключиться" << std::endl;
    std::cout << "3. Выход" << std::endl;
    std::cout << "Выберите действие: ";
}

void ConsoleUI::onQuoteReceived(const std::string& quote) {
    std::cout << "\n>>> Цитата: " << quote << std::endl;
    std::cout << std::endl;
}

void ConsoleUI::onError(const std::string& error) {
    std::cerr << "\n!!! Ошибка: " << error << std::endl;
    if (!networkClient_->isConnected()) {
        running_ = false;
    }
}

