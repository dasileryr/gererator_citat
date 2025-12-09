#ifndef QUOTE_SERVER_H
#define QUOTE_SERVER_H

#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <map>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <ctime>

#pragma comment(lib, "ws2_32.lib")

// Информация о клиентском соединении
struct ClientInfo {
    SOCKET socket;
    std::string address;
    std::time_t connectTime;
    std::vector<std::string> receivedQuotes;
    std::time_t disconnectTime;
    bool isActive;
    
    ClientInfo() : socket(INVALID_SOCKET), connectTime(0), disconnectTime(0), isActive(false) {}
};

// Сервер для генерации цитат
class QuoteServer {
private:
    SOCKET serverSocket_;
    int port_;
    std::atomic<bool> running_;
    std::vector<std::string> quotes_;
    std::vector<std::thread> clientThreads_;
    std::mutex clientsMutex_;
    std::map<SOCKET, ClientInfo> clients_;
    std::string logFile_;
    
    void loadQuotes();
    void acceptClients();
    void handleClient(SOCKET clientSocket, const std::string& clientAddress);
    void logConnection(const ClientInfo& client, bool isConnect);
    std::string formatTime(std::time_t time);
    std::thread acceptThread_;
    
public:
    QuoteServer(int port, const std::string& logFile = "server.log");
    ~QuoteServer();
    
    bool start();
    void stop();
    bool isRunning() const;
};

#endif // QUOTE_SERVER_H

