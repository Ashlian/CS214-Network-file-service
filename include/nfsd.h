#ifndef NFSD_H
#define NFSD_H

#define DEFAULT_SOURCE
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netdb.h>
#include "arraylist.h"

typedef struct {
    char *file_name;
    pthread_mutex_t lock;
    pthread_cond_t no_writes;
    pthread_cond_t no_reads;
} file_t;

typedef struct {
    file_t curr_file;
    file_storage_t *next;
} file_storage_t;

typedef struct {
    int sock; // clients connection socket
    socklen_t addr_len; 
    char *buf;
    int len, cap;
    // TODO: Add file descriptors?
} client_t;

// TODO: Add client struct to handle mutliple messages

int socket_init(char *port_num);
int files_init(char *dir, file_storage_t *file_storage);
int parse_args(char *cmd_buf, arraylist_t *args);
int run_cmd(arraylist_t * args);
int is_cmd(char *cmd);

void *client_thread(void *arg);

#endif