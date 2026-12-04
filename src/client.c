#include "client.h"


static int parse_fd(const char *data);
static int cmd_list(Client *client);
static int cmd_open(Client *client, char mode, int fd, const char *name);
static int cmd_close(Client *client, int fd);
static int cmd_read(Client *client, int fd, size_t len);
static int cmd_write(Client *client, int fd, const char *data, size_t len);
static OpenFile *find_open(Client *client, int client_fd);

/*
 * Takes in the arguments and runs the command given
 */
int run_cmd(const Message *msg, Client *client) {
    MessageStatus status;
    char *cmd = msg->argv[0];

    if (strcmp(cmd, "LI") == 0) {
        status = cmd_list(client);
    } else if (strcmp(cmd, "OP") == 0) {
        char mode = msg->argv[1][0];
        if ((mode != 'R' && mode != 'W') || msg->argv[1][1] != '\0') {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }

        int client_fd = parse_fd(msg->argv[2]);
        if (client_fd < 0) {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }

        const char *file_name = msg->argv[3];
        if (file_name[0] == '\0') {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }

        status = cmd_open(client, mode, client_fd, file_name);
    } else if (strcmp(cmd, "CL") == 0) {
        int requested_fd = parse_fd(msg->argv[1]);
        if (requested_fd < 0) {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }

        status = cmd_close(client, requested_fd);
    } else if (strcmp(cmd, "RE") == 0) {
        int fd = parse_fd(msg->argv[1]);
        if (fd < 0) {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }
        size_t len;
        if (parse_len(msg->argv[2], &len) < 0) {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }

        status = cmd_read(client, fd, len);
    } else if (strcmp(cmd, "WR") == 0) {
        int fd = parse_fd(msg->argv[1]);
        if (fd < 0) {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }

        size_t len;
        if (parse_len(msg->argv[2], &len) < 0) {
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_MALFORMED;
        }

        status = cmd_write(client, fd, msg->argv[3], len);
    } else {
        status = MSG_MALFORMED;
    }

    if (status == MSG_MALFORMED) {
        send_error(client->sock_fd, ERR_MALFORMED);
    }
    return status;
}

void client_cleanup(Client *client) {
    pthread_mutex_lock(&files_lock);

    for (int i = 0; i < MAX_OPEN; i++) {
        OpenFile *of = &client->files[i];

        // Check if open file is in use
        if (!of->in_use) {
            continue;
        }
        // Close file descriptor
        close(of->real_fd);
        // Decrement its user counter
        if (of->mode == 'R') {
            of->file->readers--;
        } else {
            of->file->writer = 0;
        }
        // Mark it not in use
        of->in_use = 0;
    }

    pthread_mutex_unlock(&files_lock);

    close(client->sock_fd);
    free(client);
}

static int cmd_list(Client *client) {
    size_t cap = 256, len = 0;

    char *body = malloc(cap);
    if (!body) {
        perror("Malloc");
        send_error(client->sock_fd, ERR_UNKNOWN);
        return MSG_ERROR;
    }

    pthread_mutex_lock(&files_lock);

    if (file_list == NULL) {
        pthread_mutex_unlock(&files_lock);
        free(body);
        send_text(client->sock_fd, NULL, 0);
        return MSG_SUCCESS;
    }

    for (FileEntry *curr_file = file_list; curr_file != NULL; curr_file = curr_file->next) {
        char status;
        if (curr_file->writer)
            status = 'w';
        else if (curr_file->readers > 0)
            status = 'r';
        else
            status = '-';

        size_t need = strlen(curr_file->name) + 4;

        if (len + need > cap) {
            while (len + need > cap)
                cap *= 2;
            char *bigger = realloc(body, cap);
            if (!bigger) {
                free(body);
                perror("Malloc");
                pthread_mutex_unlock(&files_lock);
                send_error(client->sock_fd, ERR_UNKNOWN);
                return MSG_ERROR;
            }
            body = bigger;
        }
        len += snprintf(body + len, cap - len, "%c %s\n", status, curr_file->name);
    }

    pthread_mutex_unlock(&files_lock);
    send_text(client->sock_fd, body, len);
    free(body);
    return MSG_SUCCESS;
}

static int cmd_open(Client *client, char mode, int fd, const char *name) {
    int slot = -1;

    for (int i = 0; i < MAX_OPEN; i++) {
        OpenFile curFile = client->files[i];
        if (curFile.in_use && curFile.client_fd == fd) {
            // File is already in use by this client
            send_error(client->sock_fd, ERR_MALFORMED);
            return MSG_SUCCESS;
        } else if (!curFile.in_use && slot == -1) {
            // Unused slot found, but still scan rest in case.
            slot = i;
        }
    }

    if (slot == -1) {
        // No open slots in files
        send_error(client->sock_fd, ERR_FILE_UNKNOWN);
        return MSG_SUCCESS;
    }

    pthread_mutex_lock(&files_lock);

    FileEntry *file = find_file(name);
    if (!file && mode == 'R') {
        // File was not found.
        pthread_mutex_unlock(&files_lock);
        send_error(client->sock_fd, ERR_NOT_FOUND);
        return MSG_SUCCESS;
    }

    if (file && file->readers > 0 && mode == 'W') {
        // Write mode can't have any readers.
        pthread_mutex_unlock(&files_lock);
        send_error(client->sock_fd, ERR_OPEN_READING);
        return MSG_SUCCESS;
    }

    if (file && file->writer > 0) {
        // Another client is already writing to this file.
        pthread_mutex_unlock(&files_lock);
        send_error(client->sock_fd, ERR_OPEN_WRITING);
        return MSG_SUCCESS;
    }

    int filesAdded = 0;
    if (mode == 'W' && !file) {
        file = add_file(name);
        if (!file) {
            pthread_mutex_unlock(&files_lock);
            send_error(client->sock_fd, ERR_UNKNOWN);
            return MSG_ERROR;
        }

        filesAdded = 1;
    }

    int real_fd = open_file(name, mode);
    if (real_fd < 0) {
        // Remove added file if open_file fails.
        if (filesAdded > 0) {
            file_list = file->next;
            free(file->name);
            free(file);
        }

        pthread_mutex_unlock(&files_lock);
        send_error(client->sock_fd, ERR_FILE_UNKNOWN);
        return MSG_ERROR;
    }

    if (mode == 'R') {
        file->readers++;
    } else {
        file->writer = 1;
    }

    OpenFile openFile = {
        .in_use = 1, .client_fd = fd, .real_fd = real_fd, .mode = mode, .file = file};

    client->files[slot] = openFile;

    pthread_mutex_unlock(&files_lock);
    send_ok(client->sock_fd);
    return MSG_SUCCESS;
}

static int cmd_close(Client *client, int fd) {
    OpenFile *of = find_open(client, fd);
    if (!of) {
        send_error(client->sock_fd, ERR_NOT_OPEN);
        return MSG_SUCCESS;
    } else {
        close(of->real_fd);
        pthread_mutex_lock(&files_lock);
        if (of->mode == 'R')
            of->file->readers--;
        else
            of->file->writer = 0;
        pthread_mutex_unlock(&files_lock);
        of->in_use = 0;
        send_ok(client->sock_fd);
        return MSG_SUCCESS;
    }
}

static int cmd_read(Client *client, int fd, size_t len) {
    OpenFile *of = find_open(client, fd);
    if (!of) {
        send_error(client->sock_fd, ERR_NOT_OPEN);
        return MSG_SUCCESS;
    } else if (of->mode != 'R') {
        send_error(client->sock_fd, ERR_OPEN_WRITING);
        return MSG_SUCCESS;
    }

    char *data = malloc(len > 0 ? len : 1);
    if (!data) {
        send_error(client->sock_fd, ERR_UNKNOWN);
        return MSG_ERROR;
    }

    size_t bytes_read = 0;
    while (bytes_read < len) {
        ssize_t bytes = read(of->real_fd, data + bytes_read, len - bytes_read);

        if (bytes < 0) {
            free(data);
            send_error(client->sock_fd, ERR_FILE_UNKNOWN);
            return MSG_ERROR;
        }
        if (bytes == 0)
            break;
        bytes_read += bytes;
    }
    send_text(client->sock_fd, data, bytes_read);
    free(data);
    return MSG_SUCCESS;
}

static int cmd_write(Client *client, int fd, const char *data, size_t len) {
    OpenFile *of = find_open(client, fd);
    if (!of) {
        send_error(client->sock_fd, ERR_NOT_OPEN);
        return MSG_SUCCESS;
    } else if (of->mode != 'W') {
        send_error(client->sock_fd, ERR_OPEN_READING);
        return MSG_SUCCESS;
    }

    size_t written = 0;

    while (written < len) {
        ssize_t bytes = write(of->real_fd, data + written, len - written);

        if (bytes <= 0) {
            send_error(client->sock_fd, ERR_FILE_UNKNOWN);
            return MSG_ERROR;
        }

        written += bytes;
    }

    send_ok(client->sock_fd);
    return MSG_SUCCESS;
}

// find the entry for a client descriptor, or NULL
static OpenFile *find_open(Client *client, int client_fd) {
    for (int i = 0; i < MAX_OPEN; i++)
        if (client->files[i].in_use && client->files[i].client_fd == client_fd)
            return &client->files[i];
    return NULL;
}

static int parse_fd(const char *data) {
    if (data[0] == '\0')
        return -1;

    int fd = 0;

    for (size_t i = 0; data[i] != '\0'; i++) {
        if (!isdigit((unsigned char)data[i]))
            return -1;

        int digit = data[i] - '0';

        if (fd > (INT_MAX - digit) / 10)
            return -1;

        fd = fd * 10 + digit;
    }

    return fd;
}
