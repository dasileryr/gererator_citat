#include "quote_server.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>
#include <cstring>

QuoteServer::QuoteServer(int port, const std::string& logFile) 
    : serverSocket_(INVALID_SOCKET), port_(port), running_(false), logFile_(logFile) {
    loadQuotes();
}

QuoteServer::~QuoteServer() {
    stop();
}

void QuoteServer::loadQuotes() {
    // Загружаем цитаты из файла или используем встроенные
    quotes_ = {
        "Жизнь — это то, что происходит с тобой, пока ты строишь планы. — Джон Леннон",
        "Единственный способ делать великую работу — это любить то, что ты делаешь. — Стив Джобс",
        "Будущее принадлежит тем, кто верит в красоту своих мечтаний. — Элеонора Рузвельт",
        "Успех — это способность идти от неудачи к неудаче, не теряя энтузиазма. — Уинстон Черчилль",
        "Единственный человек, которым вы должны стать лучше, чем вчера, — это вы сами. — Неизвестный",
        "Не важно, как медленно ты идешь, до тех пор, пока ты не останавливаешься. — Конфуций",
        "Лучшее время посадить дерево было 20 лет назад. Следующее лучшее время — сейчас. — Китайская мудрость",
        "Ваше время ограничено, не тратьте его, живя чужой жизнью. — Стив Джобс",
        "Если вы можете мечтать об этом, вы можете это сделать. — Уолт Дисней",
        "Инновация отличает лидера от последователя. — Стив Джобс",
        "Жизнь — это 10% того, что с вами происходит, и 90% того, как вы на это реагируете. — Чарльз Свиндолл",
        "Единственный способ достичь невозможного — поверить, что это возможно. — Чарльз Кингсли",
        "Не ждите. Время никогда не будет идеальным. — Наполеон Хилл",
        "Два самых важных дня в вашей жизни: день, когда вы родились, и день, когда вы поняли, зачем. — Марк Твен",
        "Качество — это не действие, это привычка. — Аристотель"
    };
    
    // Пытаемся загрузить из файла quotes.txt
    std::ifstream file("quotes.txt");
    if (file.is_open()) {
        quotes_.clear();
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty()) {
                quotes_.push_back(line);
            }
        }
        file.close();
    }
}

bool QuoteServer::start() {
    if (running_) {
        return true;
    }
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Ошибка инициализации Winsock" << std::endl;
        return false;
    }
    
    serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket_ == INVALID_SOCKET) {
        std::cerr << "Ошибка создания сокета" << std::endl;
        WSACleanup();
        return false;
    }
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port_);
    
    if (bind(serverSocket_, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Ошибка привязки сокета к адресу" << std::endl;
        closesocket(serverSocket_);
        WSACleanup();
        return false;
    }
    
    if (listen(serverSocket_, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Ошибка прослушивания порта" << std::endl;
        closesocket(serverSocket_);
        WSACleanup();
        return false;
    }
    
    running_ = true;
    std::cout << "Сервер запущен на порту " << port_ << std::endl;
    
    acceptThread_ = std::thread(&QuoteServer::acceptClients, this);
    
    return true;
}

void QuoteServer::acceptClients() {
    while (running_) {
        sockaddr_in clientAddr;
        int clientAddrLen = sizeof(clientAddr);
        
        SOCKET clientSocket = accept(serverSocket_, (sockaddr*)&clientAddr, &clientAddrLen);
        
        if (clientSocket == INVALID_SOCKET) {
            if (running_) {
                std::cerr << "Ошибка принятия соединения" << std::endl;
            }
            continue;
        }
        
        char clientIP[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, INET_ADDRSTRLEN);
        std::string clientAddress = std::string(clientIP) + ":" + std::to_string(ntohs(clientAddr.sin_port));
        
        // Регистрируем клиента
        {
            std::lock_guard<std::mutex> lock(clientsMutex_);
            ClientInfo& info = clients_[clientSocket];
            info.socket = clientSocket;
            info.address = clientAddress;
            info.connectTime = std::time(nullptr);
            info.isActive = true;
            logConnection(info, true);
        }
        
        // Запускаем поток для обработки клиента
        clientThreads_.emplace_back(&QuoteServer::handleClient, this, clientSocket, clientAddress);
    }
}

void QuoteServer::handleClient(SOCKET clientSocket, const std::string& clientAddress) {
    char buffer[1024];
    
    while (running_) {
        int received = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        
        if (received <= 0) {
            break;
        }
        
        buffer[received] = '\0';
        std::string request(buffer);
        
        // Удаляем завершающие пробелы и переносы строк
        while (!request.empty() && (request.back() == '\n' || request.back() == '\r')) {
            request.pop_back();
        }
        
        if (request == "GET_QUOTE") {
            // Выбираем случайную цитату
            if (!quotes_.empty()) {
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<> dis(0, quotes_.size() - 1);
                std::string quote = quotes_[dis(gen)];
                
                // Отправляем цитату
                std::string response = quote + "\n";
                send(clientSocket, response.c_str(), response.length(), 0);
                
                // Сохраняем цитату в истории клиента
                {
                    std::lock_guard<std::mutex> lock(clientsMutex_);
                    auto it = clients_.find(clientSocket);
                    if (it != clients_.end()) {
                        it->second.receivedQuotes.push_back(quote);
                    }
                }
            }
        } else if (request == "DISCONNECT") {
            break;
        }
    }
    
    // Клиент отключился
    {
        std::lock_guard<std::mutex> lock(clientsMutex_);
        auto it = clients_.find(clientSocket);
        if (it != clients_.end()) {
            it->second.disconnectTime = std::time(nullptr);
            it->second.isActive = false;
            logConnection(it->second, false);
            clients_.erase(it);
        }
    }
    
    closesocket(clientSocket);
}

void QuoteServer::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    // Закрываем серверный сокет
    if (serverSocket_ != INVALID_SOCKET) {
        closesocket(serverSocket_);
        serverSocket_ = INVALID_SOCKET;
    }
    
    // Ждем завершения потока принятия соединений
    if (acceptThread_.joinable()) {
        acceptThread_.join();
    }
    
    // Закрываем все клиентские соединения
    {
        std::lock_guard<std::mutex> lock(clientsMutex_);
        for (auto& pair : clients_) {
            closesocket(pair.first);
        }
        clients_.clear();
    }
    
    // Ждем завершения всех потоков клиентов
    for (auto& thread : clientThreads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    clientThreads_.clear();
    
    WSACleanup();
}

bool QuoteServer::isRunning() const {
    return running_;
}

void QuoteServer::logConnection(const ClientInfo& client, bool isConnect) {
    std::ofstream log(logFile_, std::ios::app);
    if (log.is_open()) {
        if (isConnect) {
            log << "[" << formatTime(client.connectTime) << "] ПОДКЛЮЧЕНИЕ: " 
                << client.address << std::endl;
        } else {
            log << "[" << formatTime(client.disconnectTime) << "] ОТКЛЮЧЕНИЕ: " 
                << client.address << std::endl;
            log << "  Получено цитат: " << client.receivedQuotes.size() << std::endl;
            if (!client.receivedQuotes.empty()) {
                log << "  Цитаты:" << std::endl;
                for (const auto& quote : client.receivedQuotes) {
                    log << "    - " << quote << std::endl;
                }
            }
        }
        log.close();
    }
}

std::string QuoteServer::formatTime(std::time_t time) {
    char buffer[80];
    struct tm timeinfo;
    localtime_s(&timeinfo, &time);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return std::string(buffer);
}

