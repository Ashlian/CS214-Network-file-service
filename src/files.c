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
        char *file_name = dir_entry->d_name;

        if (file_type == DT_REG) {
            // TODO: Set up file data and add to linked list
            FileEntry *new_file = add_file(file_name);
            if (!new_file) {
                closedir(dir_ptr);
                return -1;
            }
        }
    }

    closedir(dir_ptr);
    return 1;
}

FileEntry *find_file(const char *name) {
    for (FileEntry *file = file_list; file != NULL; file = file->next) {
        if (strcmp(file->name, name) == 0)
            return file;
    }
    return NULL;
}

FileEntry *add_file(const char *name) {
    FileEntry *new_file = malloc(sizeof(FileEntry));
    if (!new_file) {
        perror("malloc");
        return NULL;
    }

    char *copy = strdup(name);
    if (!copy) {
        perror("strdup");
        free(new_file);
        return NULL;
    }

    new_file->name = copy;
    new_file->readers = 0;
    new_file->writer = 0;

    // Add to front of linked list.
    new_file->next = file_list;
    file_list = new_file;
    return new_file;
}

int open_file(const char *name, char mode) {
    size_t path_len = strlen(base_dir) + strlen(name) + 2;

    char *path = malloc(path_len);
    if (!path) {
        return -1;
    }

    snprintf(path, path_len, "%s/%s", base_dir, name);

    int flags = mode == 'W' ? O_WRONLY | O_CREAT | O_TRUNC : O_RDONLY;

    int open_fd = open(path, flags, 0666);
    free(path);
    if (open_fd < 0) {
        return -1;
    }

    return open_fd;
}
