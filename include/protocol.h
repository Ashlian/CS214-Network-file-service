#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define BUFFER_SIZE 4096
#define MAX_ARGS 4
typedef struct {
    char buf[BUFFER_SIZE];
    size_t pos;
    size_t len;
} InputBuffer;

typedef struct {
    int argc;
    char *argv[MAX_ARGS];
    size_t payload_len;
} Message;

int read_message(int fd, Message *msg, InputBuffer *input);
void clear_message(Message *msg);

#endif
