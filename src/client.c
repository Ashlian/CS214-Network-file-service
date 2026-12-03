#include "client.h"

// TODO
/*
 * Takes in the arguments and runs the command given
 */
int run_cmd(const Message *cmd, Client *client) { 
    char *curr_cmd = cmd->argv[0];
    if (strcmp(curr_cmd, "LI") == 0) {
        size_t cap = 256, len = 0;
        char *body = malloc(cap);
        if (!body) {
            perror("Malloc");
            // Is this the right error?
            send_error(client->sock_fd, ERR_UNKNOWN); 
            return -1;
        }

        if (file_list == NULL) {
            send_text(client->sock_fd, NULL, len);
            return 1;
        }
        
        for (FileEntry *curr_file = file_list; curr_file != NULL; curr_file = curr_file->next) {
            char status;
            if(curr_file->writing) 
                status = 'w';
            else if (curr_file->readers > 0) 
                status = 'r';
            else   
                status = '-';
            
            size_t need = strlen(curr_file->name) + 4;

            if(len + need > cap) {
                while (len + need > cap) cap *= 2;
                char *bigger = realloc(body, cap);
                if (!bigger) { 
                    free(body); 
                    perror("Malloc");
                    // Is this the right error?
                    send_error(client->sock_fd, ERR_UNKNOWN); 
                    return -1;
                }
                body = bigger;
            }
            len += snprintf(body + len, cap-len, "%c %s\n", status, curr_file->name);
        } 
        // Can I just assume that send_text will work?
        send_text(client->sock_fd, body, len);
    }
    else if (strcmp(curr_cmd, "OP") == 0) {

    }
    else if (strcmp(curr_cmd, "CL") == 0) {

    }
    else if (strcmp(curr_cmd, "RE") == 0) {

    }
    else if (strcmp(curr_cmd, "WR") == 0) {

    }
    else {
        // Malformed message
    }
    return 1;
}