#ifndef FILES_H
#define FILES_H

#define DEFAULT_SOURCE
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>

// Represents each file in the directory (shared by all threads)
typedef struct {
    char *name;
    int readers;
    int writing;
    struct FileEntry *next;
} FileEntry;

// 
typedef struct {
    int in_use; // if slot is in use
    int client_fd; // client-side fd
    int real_fd; // server-side fd
    char mode; // W or R
    FileEntry *file;
} OpenFile;


int files_init(char *dir, FileEntry *file_storage);

#endif