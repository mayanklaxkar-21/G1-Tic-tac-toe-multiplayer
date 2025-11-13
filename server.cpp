// server_game.cpp
#define _WIN32_WINNT 0x0601
#include <iostream>
#include <string>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUF 1024

char board[9];

void reset_board() {
    for (int i = 0; i < 9; ++i) board[i] = '1' + i;
}

std::string board_str() {
    std::string s;
    s += "\n";
    s += " "; s += board[0]; s += " | "; s += board[1]; s += " | "; s += board[2]; s += "\n";
    s += "---|---|---\n";
    s += " "; s += board[3]; s += " | "; s += board[4]; s += " | "; s += board[5]; s += "\n";
    s += "---|---|---\n";
    s += " "; s += board[6]; s += " | "; s += board[7]; s += " | "; s += board[8]; s += "\n";
    return s;
}

int check_winner() {
    int wins[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    for (int i=0;i<8;i++) {
        int a=wins[i][0], b=wins[i][1], c=wins[i][2];
        if (board[a]==board[b] && board[b]==board[c]) {
            if (board[a]=='X') return 1;
            if (board[a]=='O') return 2;
        }
    }
    bool full = true;
    for (int i=0;i<9;i++) if (board[i] != 'X' && board[i] != 'O') full = false;
    if (full) return 0;
    return -1; // ongoing
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        std::cerr << "WSAStartup failed\n"; return 1;
    }

    reset_board();

    SOCKET server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) { std::cerr<<"Socket error\n"; WSACleanup(); return 1; }

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(PORT);

    if (bind(server_sock, (sockaddr*)&serv_addr, sizeof(serv_addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed. Error: " << WSAGetLastError() << "\n"; closesocket(server_sock); WSACleanup(); return 1;
    }

    listen(server_sock, 1);
    std::cout << "Server listening on port " << PORT << " ...\nWaiting for client to connect...\n";

    sockaddr_in cli_addr{};
    int cli_len = sizeof(cli_addr);
    SOCKET client_sock = accept(server_sock, (sockaddr*)&cli_addr, &cli_len);
    if (client_sock == INVALID_SOCKET) { std::cerr << "Accept failed\n"; closesocket(server_sock); WSACleanup(); return 1; }

    // ✅ FIXED: use inet_ntoa instead of inet_ntop (Windows compatible)
    char* client_ip = inet_ntoa(cli_addr.sin_addr);
    std::cout << "Client connected from " << client_ip << "\n";

    // Game loop
    int turn = 0; // 0 = server (X), 1 = client (O)
    char buf[BUF];

    // initial send: info
    std::string welcome = "Welcome to Tic-Tac-Toe! You are O (client). Server is X.\n";
    send(client_sock, welcome.c_str(), (int)welcome.size(), 0);

    while (true) {
        // send board to both sides (server prints locally; client receives)
        std::string b = board_str();
        std::cout << b;
        // send board text to client
        std::string sendBoard = "BOARD\n" + b;
        send(client_sock, sendBoard.c_str(), (int)sendBoard.size(), 0);

        if (turn == 0) {
            // server's move (local)
            int mv;
            while (true) {
                std::cout << "Your move (1-9): ";
                if (!(std::cin >> mv)) { std::cin.clear(); std::string dummy; std::getline(std::cin,dummy); continue; }
                mv -= 1;
                if (mv < 0 || mv > 8 || board[mv]=='X' || board[mv]=='O') {
                    std::cout << "Invalid move, try again.\n";
                    continue;
                }
                break;
            }
            board[mv] = 'X';
        } else {
            // client's move: prompt client
            std::string prompt = "YOUR_MOVE\n";
            send(client_sock, prompt.c_str(), (int)prompt.size(), 0);

            memset(buf,0,BUF);
            int r = recv(client_sock, buf, BUF-1, 0);
            if (r <= 0) {
                std::cout << "Client disconnected.\n";
                break;
            }
            buf[r] = '\0';
            // expecting a number string like "5" or "5\n"
            int mv = atoi(buf) - 1;
            if (mv < 0 || mv > 8 || board[mv]=='X' || board[mv]=='O') {
                // invalid move from client: inform and retry client's turn
                std::string bad = "INVALID\n";
                send(client_sock, bad.c_str(), (int)bad.size(), 0);
                std::cout << "Client sent invalid move (" << buf << "), asking again.\n";
                continue; // client's turn again
            }
            board[mv] = 'O';
        }

        int res = check_winner();
        if (res >= 0) {
            // send final board
            std::string finalBoard = "BOARD\n" + board_str();
            send(client_sock, finalBoard.c_str(), (int)finalBoard.size(), 0);

            if (res == 1) {
                std::cout << "Server (X) wins!\n";
                std::string msg = "RESULT\nServer (X) wins!\n";
                send(client_sock, msg.c_str(), (int)msg.size(), 0);
            } else if (res == 2) {
                std::cout << "Client (O) wins!\n";
                std::string msg = "RESULT\nClient (O) wins!\n";
                send(client_sock, msg.c_str(), (int)msg.size(), 0);
            } else { // draw
                std::cout << "Game Draw!\n";
                std::string msg = "RESULT\nDraw!\n";
                send(client_sock, msg.c_str(), (int)msg.size(), 0);
            }
            break;
        }

        // next turn
        turn = 1 - turn;
    }

    closesocket(client_sock);
    closesocket(server_sock);
    WSACleanup();
    return 0;
}
