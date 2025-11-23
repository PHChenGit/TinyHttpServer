#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <string>

class TcpServer {
    public:
        // --- Create Socket ---
        // AF_INET: IPv4
        // SOCK_STREAM: TCP (HTTP 基於 TCP)
        // 0: 自動選擇協議 (通常是 IPPROTO_TCP)
        TcpServer(std::string ip_addr, int port);
        ~TcpServer();

        void startListen();
        int acceptConnection();
    private:
        std::string _ip_addr;
        int _port;
        int _server_fd;
        struct sockaddr_in _address;
        unsigned int _socketAddress_len;

        void exitWithError(const std::string &errorMessage);
};
#endif