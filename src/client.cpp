#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <chrono>
#include "protocol.h"

void test_random_jitter(int sock, sockaddr_in server_addr) {
    for (int i=0; i < 30; ++i) {
        Packet packet{i};
        sendto(sock, &packet, sizeof(Packet), 0, (const sockaddr *)&server_addr, sizeof(server_addr));

        std::this_thread::sleep_for(std::chrono::seconds((rand() % 5) + 1));
    }
}

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in server_addr = {};
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    std::cout << "CLIENT STARTED..." << std::endl;

    test_random_jitter(sock, server_addr);
    
    close(sock);

    return 0;
}