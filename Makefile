CC = gcc
CFLAGS = -std=c99 -g -Wall -fsanitize=address,undefined -Iinclude -pthread -D_POSIX_C_SOURCE=200112L

all: build/nfsd

build:
	mkdir -p build

build/arraylist.o: src/arraylist.c include/arraylist.h | build
	$(CC) $(CFLAGS) -c src/arraylist.c -o build/arraylist.o

build/main.o: src/main.c include/server.h include/client.h include/files.h | build
	$(CC) $(CFLAGS) -c src/main.c -o build/main.o

build/server.o: src/server.c include/server.h | build
	$(CC) $(CFLAGS) -c src/server.c -o build/server.o

build/client.o: src/client.c include/client.h include/protocol.h include/files.h include/arraylist.h | build
	$(CC) $(CFLAGS) -c src/client.c -o build/client.o

build/files.o: src/files.c include/files.h | build
	$(CC) $(CFLAGS) -c src/files.c -o build/files.o

build/protocol.o: src/protocol.c include/protocol.h include/arraylist.h | build
	$(CC) $(CFLAGS) -c src/protocol.c -o build/protocol.o

build/nfsd: build/main.o build/server.o build/client.o build/files.o build/protocol.o build/arraylist.o
	$(CC) $(CFLAGS) $^ -o build/nfsd

clean:
	rm -rf build

.PHONY: all clean