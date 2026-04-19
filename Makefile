CXXFLAGS:= g++ -std=c++20 -Wall -Wextra

main: client server

client: src/client.cpp src/protocol.h
	$(CXXFLAGS) src/client.cpp -o client

server: src/server.cpp src/protocol.h
	$(CXXFLAGS) src/server.cpp -o server

clean:
	rm -rf *.o main
