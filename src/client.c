#include "client.h"

static int cmd_list(Client *client);
static int cmd_open(Client *client);
static int cmd_close(Client *client);
static int cmd_read(Client *client);
static int cmd_write(Client *client);

// TODO
/*
 * Takes in the arguments and runs the command given
 */
int run_cmd(const Message *msg, Client *client) {
    MessageStatus status;
    char *cmd = msg->argv[0];

    if (strcmp(cmd, "LI") == 0) {
        status = cmd_list(client);
    } else if (strcmp(cmd, "OP") == 0) {

    } else if (strcmp(cmd, "CL") == 0) {

    } else if (strcmp(cmd, "RE") == 0) {

    } else if (strcmp(cmd, "WR") == 0) {

    } else {
        status = MSG_MALFORMED;
    }

    if (status == MSG_MALFORMED) {
        send_error(client->sock_fd, ERR_MALFORMED);
    }
    return status;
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
        return send_text(client->sock_fd, NULL, 0) == 0 ? MSG_SUCCESS : MSG_ERROR;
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
    int result = send_text(client->sock_fd, body, len);
    free(body);
    return result == 0 ? MSG_SUCCESS : MSG_ERROR;
}