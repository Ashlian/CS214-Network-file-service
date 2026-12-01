#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "arraylist.h"

int parse_args(char *cmd_buf, arraylist_t *args);
int is_cmd(char *cmd);

#endif