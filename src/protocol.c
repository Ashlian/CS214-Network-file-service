#include "protocol.h"

static int get_code_count(const char *code);
static int append_field(Message *msg, const char *field);
static int read_field(int fd, char *field, InputBuffer *input);

/**
 * @brief Read a command code and its arguments (excluding WR payloads).
 * @param fd Input descriptor.
 * @param msg Message receiving allocated arguments.
 * @param input Reusable input buffer.
 * @return 1 on success, 0 on initial EOF, or -1 on error.
 */
int read_message(int fd, Message *msg, InputBuffer *input) {
    char field[BUFFER_SIZE];

    int status = read_field(fd, field, input);
    if (status <= 0) {
        return status;
    }

    int argc = get_code_count(field);
    if (argc < 0) {
        return -1;
    }

    if (append_field(msg, field) == -1)
        return -1;
    // TODO: Handle WR separately

    for (int i = 0; i < argc; i++) {
        status = read_field(fd, field, input);
        if (status <= 0) {
            return -1;
        }

        if (append_field(msg, field) == -1)
            return -1;
    }

    return 1;
}

/**
 * @brief Read a pipe-delimited field.
 * @param fd Input descriptor.
 * @param field Output string with BUFFER_SIZE bytes available.
 * @param input Reusable input buffer.
 * @return 1 on success, 0 on initial EOF, or -1 on error.
 */
static int read_field(int fd, char *field, InputBuffer *input) {
    size_t idx = 0;

    while (1) {
        if (input->pos >= input->len) {
            ssize_t bytes = read(fd, input->buf, BUFFER_SIZE);

            if (bytes < 0) {
                perror("read");
                return -1;
            }

            if (bytes == 0)
                return idx == 0 ? 0 : -1;

            input->pos = 0;
            input->len = (size_t)bytes;
        }

        char c = input->buf[input->pos++];

        if (c == '|') {
            field[idx] = '\0';
            return 1;
        }

        if (idx >= BUFFER_SIZE - 1) {
            fprintf(stderr, "InputBuffer overflow\n");
            return -1;
        }

        field[idx++] = c;
    }
}

/**
 * @brief Append an allocated copy of a field.
 * @param msg Destination message.
 * @param field String to copy.
 * @return 0 on success or -1 on failure.
 */
static int append_field(Message *msg, const char *field) {
    if (msg->argc >= MAX_ARGS) {
        return -1;
    }

    char *copy = strdup(field);
    if (!copy)
        return -1;

    msg->argv[msg->argc++] = copy;

    return 0;
}

/**
 * @brief Free arguments and reset the argument count and payload length.
 * @param msg Message to clear.
 */
void clear_message(Message *msg) {
    for (int i = 0; i < msg->argc; i++) {
        free(msg->argv[i]);
    }
    msg->argc = 0;
    msg->payload_len = 0;
}

/**
 * @brief Look up a command's argument count.
 * @param code Command code.
 * @return Argument count, or -1 for an unknown code.
 */
static int get_code_count(const char *code) {
    if (strcmp(code, "LI") == 0)
        return 0;
    if (strcmp(code, "OP") == 0)
        return 3;
    if (strcmp(code, "CL") == 0)
        return 1;
    if (strcmp(code, "RE") == 0)
        return 2;
    if (strcmp(code, "WR") == 0)
        return 3;

    return -1;
}
