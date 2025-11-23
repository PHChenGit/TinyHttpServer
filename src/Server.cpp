#include "Server.h"
#include <iostream>
#include <unistd.h> // close, read, write
#include <cstring>  // memset

TcpServer::TcpServer(std::string ip_addr, int port): _ip_addr(ip_addr), _port(port), _socketAddress_len(sizeof(_address)) {
    _address.sin_family = AF_INET; // IPv4
    _address.sin_addr.s_addr = INADDR_ANY; // 監聽本機所有 IP (0.0.0.0)
    _address.sin_port = htons(_port);

    _server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_server_fd < 0) {
        exitWithError("Cannot create socket");
    }

    struct timeval timeout;
    timeout.tv_sec = 1;  // 1秒超時
    timeout.tv_usec = 0;
    if (setsockopt(_server_fd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout)) < 0) {
        exitWithError("setsockopt failed");
    }
};

TcpServer::~TcpServer() {
    if (_server_fd > 0) {
        close(_server_fd);
        std::cout << "[TcpServer] Server socket closed." << std::endl;
    }
};

void TcpServer::startListen() {
    if (bind(_server_fd, (struct sockaddr*)&_address, _socketAddress_len) < 0) {
        exitWithError("Bind failed");
    }

    if (listen(_server_fd, 3) < 0) {
        exitWithError("Listen failed");
    }

    std::cout << "Server is listening on port " << _port << "..." << std::endl;

};

int TcpServer::acceptConnection() {
    int new_socket = accept(_server_fd, (struct sockaddr*)&_address, &_socketAddress_len);
    return new_socket;
};

void TcpServer::exitWithError(const std::string &errorMessage) {
    std::cerr << "Error: " << errorMessage << std::endl;
    exit(1);
}