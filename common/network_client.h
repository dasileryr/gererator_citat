#ifndef NETWORK_CLIENT_H
#define NETWORK_CLIENT_H

#include <string>
#include <functional>

// Абстрактный интерфейс для сетевого клиента
// Позволяет легко заменить реализацию для разных UI
class NetworkClient {
public:
    virtual ~NetworkClient() = default;
    
    // Подключение к серверу
    virtual bool connect(const std::string& host, int port) = 0;
    
    // Отключение от сервера
    virtual void disconnect() = 0;
    
    // Проверка подключения
    virtual bool isConnected() const = 0;
    
    // Запрос цитаты у сервера
    virtual bool requestQuote() = 0;
    
    // Установка callback для получения цитат
    virtual void setQuoteCallback(std::function<void(const std::string&)> callback) = 0;
    
    // Установка callback для ошибок
    virtual void setErrorCallback(std::function<void(const std::string&)> callback) = 0;
};

#endif // NETWORK_CLIENT_H

