CC = gcc
CFLAGS = -std=c99 -g -Wall -fsanitize=address,undefined -Iinclude

all: build/nfsd

build:
	mkdir -p build

build/arraylist.o: src/arraylist.c include/arraylist.h | build
	$(CC) $(CFLAGS) -c src/arraylist.c -o build/arraylist.o

build/nfsd.o: src/nfsd.c include/nfsd.h | build
	$(CC) $(CFLAGS) -c src/nfsd.c -o build/nfsd.o

build/nfsd: build/nfsd.o build/arraylist.o
	$(CC) $(CFLAGS) build/nfsd.o build/arraylist.o -pthread -o build/nfsd 

clean:
	rm -rf build

.PHONY: all clean