CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -lws2_32

# Директории
SERVER_DIR = server
CLIENT_DIR = client
COMMON_DIR = common

# Исходные файлы
SERVER_SOURCES = $(SERVER_DIR)/main.cpp $(SERVER_DIR)/quote_server.cpp
CLIENT_SOURCES = $(CLIENT_DIR)/main.cpp $(CLIENT_DIR)/ui_console.cpp $(COMMON_DIR)/network_client_impl.cpp

# Объектные файлы
SERVER_OBJECTS = $(SERVER_SOURCES:.cpp=.o)
CLIENT_OBJECTS = $(CLIENT_SOURCES:.cpp=.o)

# Исполняемые файлы
SERVER_EXEC = server.exe
CLIENT_EXEC = client.exe

.PHONY: all clean server client

all: server client

server: $(SERVER_EXEC)

client: $(CLIENT_EXEC)

$(SERVER_EXEC): $(SERVER_OBJECTS)
	$(CXX) $(SERVER_OBJECTS) -o $(SERVER_EXEC) $(LDFLAGS)

$(CLIENT_EXEC): $(CLIENT_OBJECTS)
	$(CXX) $(CLIENT_OBJECTS) -o $(CLIENT_EXEC) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(SERVER_OBJECTS) $(CLIENT_OBJECTS) $(SERVER_EXEC) $(CLIENT_EXEC) server.log

