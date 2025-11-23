#include <iostream>
#include <sys/socket.h> // Linux/macOS 的 Socket API
#include <netinet/in.h> // 定義 sockaddr_in 結構
#include <unistd.h>     // 定義 read, write, close
#include <cstring>      // 定義 memset, strlen
#include <csignal>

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
    // --- 1. 建立 Socket (Create Socket) ---
    // AF_INET: IPv4
    // SOCK_STREAM: TCP (HTTP 基於 TCP)
    // 0: 自動選擇協議 (通常是 IPPROTO_TCP)
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    
    if (server_fd == 0) {
        perror("Socket creation failed"); // perror 會印出系統錯誤訊息
        return -1;
    }

    // NEW: 設定 Socket 選項 - 讓 accept 有超時機制 (Timeout)
    // 如果不設這個，accept 會永遠卡住，就算 server_running 變成 0，程式也無法執行到 while 的檢查點
    struct timeval timeout;
    timeout.tv_sec = 1;  // 1秒超時
    timeout.tv_usec = 0;
    if (setsockopt(server_fd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout)) < 0) {
        perror("setsockopt failed");
        return -1;
    }

    // --- 2. 設定 Server 地址結構 (Bind Config) ---
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    
    // 初始化記憶體 (好的 C/C++ 習慣)
    std::memset(&address, 0, sizeof(address)); 
    
    address.sin_family = AF_INET;         // IPv4
    address.sin_addr.s_addr = INADDR_ANY; // 監聽本機所有 IP (0.0.0.0)
    address.sin_port = htons(PORT);       // Host to Network Short (將 Port 轉為網路字節序)

    // 綁定 Port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        return -1;
    }

    // --- 3. 開始監聽 (Listen) ---
    // 3: Backlog, 等待隊列的最大長度
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        return -1;
    }

    std::cout << "Server is listening on port " << PORT << "..." << std::endl;

    while (server_running) {
        std::cout << "\nWaiting for connection..." << std::endl;

        // 接受連線：這是一個 Blocking Call，程式會停在這裡直到有人連線
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        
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

    // 關閉 Server Socket (實際上上面的 while(true) 不會跑到這裡，除非強制終止)
    close(server_fd);
    return 0;
}