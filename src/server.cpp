#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <thread>
#include <chrono>
#include "protocol.h"

JitterBuffer jitterBuffer;
enum mode { BUFFERING, STABLE };
auto start = std::chrono::steady_clock::now();

void dumpBuffer() {
    for (int i=0; i<jitterBuffer.getSize(); ++i) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start);
        Packet popped = jitterBuffer.pop();
        std::cout << "[ " << elapsed.count() << " s ] | Processed Packet " << popped.sequence_number << " | Buffer Size: " << jitterBuffer.getSize() << std::endl;
    }
}

void receive_packet() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    Packet packet;

    memset(&server_addr, 0, sizeof(server_addr));
    memset(&client_addr, 0, sizeof(client_addr));
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(sock, (const struct sockaddr*)&server_addr, sizeof(server_addr));

    std::cout << "SERVER STARTED..." << std::endl;

    while (true) {
        int p = recvfrom(sock, &packet, sizeof(Packet), 0, (struct sockaddr *)&client_addr, &client_len);
        if (p > 0) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start);
            packet.timestamp = elapsed.count();
            jitterBuffer.push(packet);
            // std::cout << "[ " << packet.timestamp << " s ] | Received Packet " << packet.sequence_number << " | Buffer Size: " << jitterBuffer.getSize() << std::endl;
        }
    }

    close(sock);
}

void process_packet() {
    const int HWM = 10;
    const int LWM = 2;
    mode current_mode = BUFFERING;
    auto start_timer = std::chrono::steady_clock::now();

    while (true) {
        if (current_mode == BUFFERING) {
            if (jitterBuffer.getSize() >= HWM) { current_mode = STABLE; } 
            if (jitterBuffer.getSize() < HWM) {
                auto now = std::chrono::steady_clock::now();
                auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_timer);
                if (elapsed.count() > 40) {
                    std::cout << "Dumping Buffer..." << std::endl;
                    dumpBuffer();
                    std::cout << "Dump complete..." << std::endl;
                    start_timer = std::chrono::steady_clock::now();
                }
            }
        }

        if (current_mode == STABLE) {
            if (jitterBuffer.getSize() <= LWM) { 
                current_mode = BUFFERING;
                start_timer = std::chrono::steady_clock::now(); 
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start);
            Packet popped = jitterBuffer.pop();
            std::cout << "[ " << elapsed.count() << " s ] | Processed Packet " << popped.sequence_number << " | Buffer Size: " << jitterBuffer.getSize() << std::endl;

        }
    }
}

int main() {
    std::thread t1(receive_packet);
    std::thread t2(process_packet);

    t1.join();
    t2.join();

    return 0;
}