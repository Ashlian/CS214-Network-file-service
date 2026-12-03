#ifndef FILES_H
#define FILES_H

#define DEFAULT_SOURCE
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

// Represents each file in the directory (shared by all threads)
typedef struct FileEntry {
    char *name;
    int readers;
    int writer;
    struct FileEntry *next;
} FileEntry;

//
typedef struct {
    int in_use;    // if slot is in use
    int client_fd; // client-side fd
    int real_fd;   // server-side fd
    char mode;     // W or R
    FileEntry *file;
} OpenFile;

extern FileEntry *file_list;
extern pthread_mutex_t files_lock;
extern char *base_dir;

int files_init(char *dir, FileEntry *file_storage);

#endif