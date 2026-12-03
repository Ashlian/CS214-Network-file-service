#include "files.h"

FileEntry *file_list = NULL;
pthread_mutex_t files_lock = PTHREAD_MUTEX_INITIALIZER;
char *base_dir = NULL;

int files_init(void) {
    DIR *dir_ptr = opendir(base_dir);
    if (!dir_ptr) {
        perror(base_dir);
        return -1;
    }

    struct dirent *dir_entry;

    while ((dir_entry = readdir(dir_ptr))) {
        unsigned char file_type = dir_entry->d_type;

        if (file_type == DT_REG) {
            // TODO: Set up file data and add to linked list
            FileEntry *new_file = malloc(sizeof(FileEntry));
            if (!new_file) {
                closedir(dir_ptr);
                return -1;
            }
            char *name = strdup(dir_entry->d_name);
            if (!name) {
                perror("strdup");
                free(new_file);
                closedir(dir_ptr);
                return -1;
            }
            new_file->name = name;
            new_file->readers = 0;
            new_file->writer = 0;

            // Add to front of linked list.
            new_file->next = file_list;
            file_list = new_file;
        }
    }

    closedir(dir_ptr);
    return 1;
}