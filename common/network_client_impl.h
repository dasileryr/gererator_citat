#ifndef NETWORK_CLIENT_IMPL_H
#define NETWORK_CLIENT_IMPL_H

#include "network_client.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <mutex>

#pragma comment(lib, "ws2_32.lib")

// Реализация сетевого клиента через TCP сокеты
class NetworkClientImpl : public NetworkClient {
private:
    SOCKET socket_;
    std::atomic<bool> connected_;
    std::thread receiveThread_;
    std::mutex callbackMutex_;
    
    std::function<void(const std::string&)> quoteCallback_;
    std::function<void(const std::string&)> errorCallback_;
    
    void receiveLoop();
    
public:
    NetworkClientImpl();
    ~NetworkClientImpl();
    
    bool connect(const std::string& host, int port) override;
    void disconnect() override;
    bool isConnected() const override;
    bool requestQuote() override;
    void setQuoteCallback(std::function<void(const std::string&)> callback) override;
    void setErrorCallback(std::function<void(const std::string&)> callback) override;
};

#endif // NETWORK_CLIENT_IMPL_H

