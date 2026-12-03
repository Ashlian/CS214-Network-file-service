#include "files.h"

FileEntry *file_list = NULL;
pthread_mutex_t files_lock = PTHREAD_MUTEX_INITIALIZER;
char *base_dir = NULL;

int files_init(char *dir, FileEntry *file_storage) {
    DIR *dir_ptr = opendir(dir);
    if (!dir_ptr) {
        perror(dir);
        return -1;
    }

    struct dirent *dir_entry;

    while ((dir_entry = readdir(dir_ptr))) {
        // Get file type/name
        unsigned char file_type = dir_entry->d_type;
        char *file_name = dir_entry->d_name;

        if (file_type == DT_REG) {
            // TODO: Set up file data and add to linked list
            FileEntry *new_file = malloc(sizeof(FileEntry));
            if (!new_file) {
                closedir(dir_ptr);
                return -1;
            }
            new_file->name = strdup(dir_entry->d_name);
            new_file->readers = 0;
            new_file->writer = 0;

            if (file_storage == NULL) {
                file_storage = &new_file;
            } else {
                file_storage->next = &new_file;
                file_storage = file_storage->next;
            }
        }
    }
    return 1;
}