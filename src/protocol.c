#include "protocol.h"

// TODO: Make sure this actually works
/*
 * After a client hits newline, split the message into arguments
 */
int parse_args(char *cmd_buf, arraylist_t *args) {
    int len = strlen(cmd_buf);
    char *endptr = cmd_buf + len;
    if (*endptr != '|') {
        return -1; // TODO: Error Handling
    }
    char *token = strtok(cmd_buf, "|");
    while (token != NULL) {
        al_append(args, token);
        token = strtok(NULL, "|");
    }
    return 1;
}

int is_cmd(char *cmd) {
    if (strcmp(cmd, "LI") == 0) {
        return 1;
    } else if (strcmp(cmd, "OP") == 0) {
        return 1;
    } else if (strcmp(cmd, "CL") == 0) {
        return 1;
    } else if (strcmp(cmd, "RE") == 0) {
        return 1;
    } else if (strcmp(cmd, "WR") == 0) {
        return 1;
    } else {
        return 0;
    }
}
