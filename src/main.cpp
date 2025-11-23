#include <iostream>
#include <unistd.h>     // 定義 read, write, close
#include <cstring>      // 定義 memset, strlen
#include <csignal>
#include "Server.h"

const std::string IP_ADDR = "0.0.0.0";
const int PORT = 8080;
const int BUFFER_SIZE = 1024;

// NEW: 全域變數，用來控制 Server 是否繼續跑
// volatile 告訴編譯器不要最佳化這個變數，因為它可能隨時被訊號處理器改變
// sig_atomic_t 保證讀寫這個變數是原子操作（不會讀到一半被中斷）
volatile sig_atomic_t server_running = 1;

// NEW: 訊號處理函式 (Signal Handler)
void handle_signal(int signal) {
    if (signal == SIGINT) {
        std::cout << "\nServer shutting down gracefully..." << std::endl;
        server_running = 0;
    }
}

int main() {
    signal(SIGINT, handle_signal);
    
    TcpServer http_server(IP_ADDR, PORT);
    http_server.startListen();

    while (server_running) {
        std::cout << "\nWaiting for connection..." << std::endl;

        int new_socket = http_server.acceptConnection();
        
        if (new_socket < 0) {
            // NEW: 檢查錯誤是否是因為 Timeout
            // EAGAIN 或 EWOULDBLOCK 代表「現在沒人連線，但我等待時間到了」
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue; // 沒事發生，重新回到 while 開頭檢查 server_running
            } else {
                perror("Accept failed");
                // 這裡不一定要 break，看你對錯誤容忍度
                continue; 
            }
        }

        // --- 5. 讀取請求 (Read Request) ---
        char buffer[BUFFER_SIZE] = {0};
        // 從 Socket 讀取資料到 buffer
        read(new_socket, buffer, BUFFER_SIZE); 
        
        // 印出收到的原始 HTTP Request
        std::cout << "--- Received Request ---" << std::endl;
        std::cout << buffer << std::endl;

        // --- 6. 發送回應 (Send Response) ---
        // 這是最基本的 HTTP Response 格式
        // 格式：Header + 兩次換行 (\r\n\r\n) + Body
        const char* http_response = 
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 15\r\n"
            "\r\n"
            "Hello C++ World";

        write(new_socket, http_response, strlen(http_response));
        std::cout << "--- Response Sent ---" << std::endl;

        // --- 7. 關閉連線 (Close) ---
        // HTTP/1.0 預設是短連線，傳完就關閉
        close(new_socket);
    }

    return 0;
}