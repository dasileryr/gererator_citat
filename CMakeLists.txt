cmake_minimum_required(VERSION 3.10)
project(QuoteGenerator)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Сервер
add_executable(server
    server/main.cpp
    server/quote_server.cpp
)

# Клиент
add_executable(client
    client/main.cpp
    client/ui_console.cpp
    common/network_client_impl.cpp
)

# Для Windows
if(WIN32)
    target_link_libraries(server ws2_32)
    target_link_libraries(client ws2_32)
endif()

