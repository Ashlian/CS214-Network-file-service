#ifndef SERVER_H
#define SERVER_H

#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int socket_init(char *port_num);

#endif