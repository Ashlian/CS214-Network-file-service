#include "protocol.h"

static int get_code_count(const char *code);
static int append_field(Message *msg, const char *field);
static MessageStatus read_field(int fd, char *field, InputBuffer *input);
static MessageStatus read_payload(int fd, char *out, size_t len, InputBuffer *input);
static int write_all(int fd, const char *buf, size_t len);

/**
 * @brief Read a command, its arguments, and any WR payload.
 * @param fd Input descriptor.
 * @param msg Message receiving allocated arguments.
 * @param input Reusable input buffer.
 * @return 1 on success, 0 on initial EOF, or -1 on error.
 */
MessageStatus read_message(int fd, Message *msg, InputBuffer *input) {
    char field[BUFFER_SIZE];

    MessageStatus status = read_field(fd, field, input);
    if (status != MSG_SUCCESS)
        return status;

    int argc = get_code_count(field);
    if (argc < 0) {
        return MSG_MALFORMED; // Unknown code
    }

    if (append_field(msg, field) == -1)
        return MSG_ERROR;

    for (int i = 0; i < argc; i++) {
        status = read_field(fd, field, input);

        if (status == MSG_ENDFILE) {
            return MSG_MALFORMED;
        }

        if (status != MSG_SUCCESS)
            return status;

        if (append_field(msg, field) == -1)
            return MSG_ERROR;
    }

    // Handle WR separately
    if (strcmp(msg->argv[0], "WR") == 0) {
        // Read length field
        size_t payload_len;
        if (parse_len(msg->argv[2], &payload_len) < 0 || payload_len == SIZE_MAX) {
            return MSG_MALFORMED;
        }

        char *payload = malloc(payload_len + 1);
        if (!payload)
            return MSG_ERROR;

        status = read_payload(fd, payload, payload_len + 1, input);

        if (status != MSG_SUCCESS) {
            free(payload);
            return status;
        }

        // Read and verify trailing '|'
        if (payload[payload_len] != '|') {
            free(payload);
            return MSG_MALFORMED;
        }
        payload[payload_len] = '\0';
        // Store payload
        msg->argv[msg->argc++] = payload;
    }

    return MSG_SUCCESS;
}

/**
 * @brief Free arguments (including any WR payload) and reset the count.
 * @param msg Message to clear.
 */
void clear_message(Message *msg) {
    for (int i = 0; i < msg->argc; i++) {
        free(msg->argv[i]);
    }
    msg->argc = 0;
}

int send_ok(int fd) { return write_all(fd, "OK|", 3); }

int send_text(int fd, const char *data, size_t len) {
    char header[128];

    int n = snprintf(header, sizeof(header), "TX|%zu|", len);

    if (n < 0 || n >= sizeof(header)) {
        return -1;
    }

    if (write_all(fd, header, n) == -1) {
        return -1;
    }

    if (write_all(fd, data, len) == -1) {
        return -1;
    }

    return write_all(fd, "|", 1);
}

int send_error(int fd, int code) {
    char buf[7];

    snprintf(buf, sizeof(buf), "ER|%02d|", code);

    return write_all(fd, buf, 6);
}
int parse_len(const char *data, size_t *out) {
    if (data[0] == '\0')
        return -1;

    size_t len = 0;

    for (size_t i = 0; data[i] != '\0'; i++) {
        if (!isdigit((unsigned char)data[i]))
            return -1;

        size_t digit = (size_t)(data[i] - '0');

        if (len > (SIZE_MAX - digit) / 10)
            return -1;

        len = len * 10 + digit;
    }

    *out = len;
    return 0;
}

/**
 * @brief Read one byte, refilling the input buffer as needed.
 * @param fd Input descriptor.
 * @param c Output byte.
 * @param input Reusable input buffer.
 * @return 1 on success, 0 on EOF, or -1 on error.
 */
static MessageStatus read_byte(int fd, char *c, InputBuffer *input) {
    if (input->pos >= input->len) {
        ssize_t bytes = read(fd, input->buf, BUFFER_SIZE);

        if (bytes < 0) {
            perror("read");
            return MSG_ERROR;
        } else if (bytes == 0)
            return MSG_ENDFILE;

        input->pos = 0;
        input->len = (size_t)bytes;
    }

    *c = input->buf[input->pos++];
    return MSG_SUCCESS;
}

/**
 * @brief Read exactly len bytes without interpreting delimiters for WR.
 * @param fd Input descriptor.
 * @param out Output buffer with at least len bytes available.
 * @param len Number of bytes to read.
 * @param input Reusable input buffer.
 * @return 1 on success or -1 on EOF or error.
 */
static MessageStatus read_payload(int fd, char *out, size_t len, InputBuffer *input) {
    size_t idx = 0;

    while (idx < len) {
        MessageStatus status = read_byte(fd, &out[idx], input);

        if (status == MSG_ENDFILE)
            return MSG_MALFORMED;

        if (status != MSG_SUCCESS)
            return status;

        idx++;
    }

    return MSG_SUCCESS;
}

/**
 * @brief Read a pipe-delimited field.
 * @param fd Input descriptor.
 * @param field Output string with BUFFER_SIZE bytes available.
 * @param input Reusable input buffer.
 * @return 1 on success, 0 on initial EOF, or -1 on error.
 */
static MessageStatus read_field(int fd, char *field, InputBuffer *input) {
    size_t idx = 0;
    MessageStatus status = 0;
    char c;

    while ((status = read_byte(fd, &c, input)) == MSG_SUCCESS) {
        if (c == '\0') {
            return MSG_MALFORMED;
        }

        if (c == '|') {
            field[idx] = '\0';
            return MSG_SUCCESS;
        }

        if (idx >= BUFFER_SIZE - 1) {
            fprintf(stderr, "InputBuffer overflow\n");
            return MSG_MALFORMED;
        }

        field[idx++] = c;
    }

    if (status == MSG_ENDFILE && idx > 0)
        return MSG_MALFORMED;

    return status;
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
        // Read payload separately
        return 2;

    return -1;
}

static int write_all(int fd, const char *buf, size_t len) {
    size_t idx = 0;

    while (idx < len) {
        ssize_t bytes = write(fd, buf + idx, len - idx);

        if (bytes <= 0) {
            return -1;
        }

        idx += bytes;
    }

    return 0;
}