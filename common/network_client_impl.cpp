#include "network_client_impl.h"
#include <iostream>
#include <cstring>

NetworkClientImpl::NetworkClientImpl() : socket_(INVALID_SOCKET), connected_(false) {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
}

NetworkClientImpl::~NetworkClientImpl() {
    disconnect();
    WSACleanup();
}

bool NetworkClientImpl::connect(const std::string& host, int port) {
    if (connected_) {
        return true;
    }
    
    socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (socket_ == INVALID_SOCKET) {
        if (errorCallback_) {
            errorCallback_("Ошибка создания сокета");
        }
        return false;
    }
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, host.c_str(), &serverAddr.sin_addr) <= 0) {
        // Попробуем как hostname
        hostent* hostEntry = gethostbyname(host.c_str());
        if (hostEntry == nullptr) {
            closesocket(socket_);
            socket_ = INVALID_SOCKET;
            if (errorCallback_) {
                errorCallback_("Не удалось разрешить адрес сервера");
            }
            return false;
        }
        serverAddr.sin_addr = *((in_addr*)hostEntry->h_addr);
    }
    
    if (::connect(socket_, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(socket_);
        socket_ = INVALID_SOCKET;
        if (errorCallback_) {
            errorCallback_("Не удалось подключиться к серверу");
        }
        return false;
    }
    
    connected_ = true;
    receiveThread_ = std::thread(&NetworkClientImpl::receiveLoop, this);
    
    return true;
}

void NetworkClientImpl::disconnect() {
    if (!connected_) {
        return;
    }
    
    connected_ = false;
    
    if (socket_ != INVALID_SOCKET) {
        closesocket(socket_);
        socket_ = INVALID_SOCKET;
    }
    
    if (receiveThread_.joinable()) {
        receiveThread_.join();
    }
}

bool NetworkClientImpl::isConnected() const {
    return connected_;
}

bool NetworkClientImpl::requestQuote() {
    if (!connected_ || socket_ == INVALID_SOCKET) {
        if (errorCallback_) {
            errorCallback_("Не подключен к серверу");
        }
        return false;
    }
    
    const char* request = "GET_QUOTE\n";
    int sent = send(socket_, request, strlen(request), 0);
    
    if (sent == SOCKET_ERROR) {
        if (errorCallback_) {
            errorCallback_("Ошибка отправки запроса");
        }
        return false;
    }
    
    return true;
}

void NetworkClientImpl::setQuoteCallback(std::function<void(const std::string&)> callback) {
    std::lock_guard<std::mutex> lock(callbackMutex_);
    quoteCallback_ = callback;
}

void NetworkClientImpl::setErrorCallback(std::function<void(const std::string&)> callback) {
    std::lock_guard<std::mutex> lock(callbackMutex_);
    errorCallback_ = callback;
}

void NetworkClientImpl::receiveLoop() {
    char buffer[4096];
    
    while (connected_) {
        int received = recv(socket_, buffer, sizeof(buffer) - 1, 0);
        
        if (received <= 0) {
            if (connected_) {
                std::lock_guard<std::mutex> lock(callbackMutex_);
                if (errorCallback_) {
                    errorCallback_("Соединение с сервером разорвано");
                }
            }
            connected_ = false;
            break;
        }
        
        buffer[received] = '\0';
        std::string message(buffer);
        
        // Удаляем завершающие пробелы и переносы строк
        while (!message.empty() && (message.back() == '\n' || message.back() == '\r')) {
            message.pop_back();
        }
        
        if (!message.empty()) {
            std::lock_guard<std::mutex> lock(callbackMutex_);
            if (quoteCallback_) {
                quoteCallback_(message);
            }
        }
    }
}

