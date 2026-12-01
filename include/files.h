#ifndef FILES_H
#define FILES_H

#define DEFAULT_SOURCE
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>

typedef struct {
    char *file_name;
    pthread_mutex_t lock;
    pthread_cond_t no_writes;
    pthread_cond_t no_reads;
} file_t;

typedef struct file_storage_t {
    file_t curr_file;
    struct file_storage_t *next;
} file_storage_t;

int files_init(char *dir, file_storage_t *file_storage);

#endif