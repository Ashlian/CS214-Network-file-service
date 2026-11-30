CC = gcc
CFLAGS = -std=c99 -g -Wall -fsanitize=address,undefined -Iinclude

all: build/nfsd

build:
	mkdir -p build

build/nfsd.o: src/nfsd.c include/nfsd.h | build
	$(CC) $(CFLAGS) -c src/nfsd.c -o build/nfsd.o

build/nfsd: build/nfsd.o
	$(CC) $(CFLAGS) -c build/nfsd. -pthread -o build/nfsd 

clean:
	rm -rf build

.PHONY: all clean