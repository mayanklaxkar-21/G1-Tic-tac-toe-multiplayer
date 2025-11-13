
#define _WIN32_WINNT 0x0601
#include <iostream>
#include <string>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUF 1024

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) { std::cerr<<"WSAStartup failed\n"; return 1; }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) { std::cerr<<"socket failed\n"; WSACleanup(); return 1; }

    std::string serverIP;
    std::cout << "Enter server IP (press Enter for localhost 127.0.0.1): ";
    std::getline(std::cin, serverIP);
    if (serverIP.empty()) serverIP = "127.0.0.1";

    sockaddr_in serv{};
    serv.sin_family = AF_INET;
    serv.sin_port = htons(PORT);
    serv.sin_addr.s_addr = inet_addr(serverIP.c_str());

    std::cout << "Connecting to " << serverIP << ":" << PORT << "...\n";
    if (connect(sock, (sockaddr*)&serv, sizeof(serv)) == SOCKET_ERROR) {
        std::cerr << "Connection failed. Error: " << WSAGetLastError() << "\n";
        closesocket(sock); WSACleanup(); return 1;
    }

    char buf[BUF];
    std::cout << "[+] Connected to server. Waiting for game...\n";

    while (true) {
        memset(buf,0,BUF);
        int r = recv(sock, buf, BUF-1, 0);
        if (r <= 0) { std::cout << "Server disconnected.\n"; break; }
        buf[r] = '\0';
        std::string msg(buf);

        // Messages can be BOARD\n<...> or YOUR_MOVE or INVALID or RESULT\n...
        if (msg.rfind("BOARD\n",0) == 0) {
            // print board text after "BOARD\n"
            std::string b = msg.substr(6);
            std::cout << b << std::endl;
        } else if (msg.rfind("YOUR_MOVE",0) == 0) {
            // it's client's turn
            std::string move;
            while (true) {
                std::cout << "Your move (1-9): ";
                std::getline(std::cin, move);
                if (move.size() == 0) continue;
                // simple validation numeric 1-9
                int m = atoi(move.c_str());
                if (m < 1 || m > 9) { std::cout << "Enter number 1-9\n"; continue; }
                break;
            }
            // send move
            send(sock, move.c_str(), (int)move.size(), 0);
        } else if (msg.rfind("INVALID",0) == 0) {
            std::cout << "Server: Invalid move, try again.\n";
            // server will send YOUR_MOVE again
        } else if (msg.rfind("RESULT\n",0) == 0) {
            std::string res = msg.substr(7);
            std::cout << "\n=== Game Over ===\n" << res << std::endl;
            break;
        } else {
            // fallback print
            std::cout << msg << std::endl;
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
