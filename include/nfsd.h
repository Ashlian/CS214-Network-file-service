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

typedef struct {
    char *file_name;
    pthread_mutex_t lock;
    pthread_cond_t no_writes;
    pthread_cond_t no_reads;
} file_t;

typedef struct {
    file_t curr_file;
    file_t *next_file;
} file_storage_t;

// TODO: Add client struct to handle mutliple messages

int server_init(int port_num, char *dir, file_storage_t *file_storage);
int parse_args(char *cmd_buf, char **argv);
int run_cmd(char **argv);

#endif