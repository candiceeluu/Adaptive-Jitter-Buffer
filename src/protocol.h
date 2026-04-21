#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <iostream>
#include <queue>
#include <mutex>
#include <condition_variable>

struct Packet {
    int sequence_number;
    long timestamp = 0;
};

class JitterBuffer {
private:
    std::queue<Packet> buffer;
    std::mutex mtx;
    std::condition_variable cv;
    int size = 0;
public:
    void push(Packet packet) {
        std::unique_lock<std::mutex> lock(mtx);
        buffer.push(packet);
        ++size;
        cv.notify_one();
    }
    Packet pop() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this] { return !buffer.empty(); });

        Packet packet = buffer.front();
        buffer.pop();
        --size;
        return packet;
    }
    int getSize() {
        return size;
    }
    bool isEmpty() {
        return size == 0;
    }
};

const int PORT = 8080;
const int BUFFER_SIZE = 1024;
const char* SERVER_IP = "127.0.0.1";

#endif