#include "files.h"

int files_init(char *dir, file_storage_t *file_storage) {
    DIR *dir_ptr = opendir(dir);
    if (!dir_ptr) {
        perror(dir);
        return -1;
    }

    struct dirent *dir_entry;
    while ((dir_entry = readdir(dir_ptr))) {
        // Get file type/name
        unsigned char file_type = dir_entry->d_type;
        const char *file_name = dir_entry->d_name;

        if (file_type == DT_REG) {
            // TODO: Set up file data and add to linked list
            file_t curr_file = {file_name, PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER,
                                PTHREAD_COND_INITIALIZER};
            file_storage_t new_file = {curr_file, NULL};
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