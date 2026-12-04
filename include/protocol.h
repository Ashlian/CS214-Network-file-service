#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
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
} Message;

typedef enum { MSG_SUCCESS = 1, MSG_ENDFILE = 0, MSG_ERROR = -1, MSG_MALFORMED = -2 } MessageStatus;

typedef enum {
    ERR_UNKNOWN = 0,
    ERR_MALFORMED = 1,
    ERR_FILE_UNKNOWN = 10,
    ERR_NOT_FOUND = 11,
    ERR_NOT_OPEN = 12,
    ERR_OPEN_READING = 13,
    ERR_OPEN_WRITING = 14
} ErrorCode;

int parse_len(const char *data, size_t *out);

int read_message(int fd, Message *msg, InputBuffer *input);
void clear_message(Message *msg);

int send_ok(int fd);
int send_error(int fd, int code);
int send_text(int fd, const char *data, size_t len);

#endif
