#include "nfsd.h"

int main(int argc, char **argv) {
    file_storage_t *file_storage = NULL;
    int listen_socket = socket_init(argv[1]);
    if (listen_socket == -1) {
        exit(EXIT_FAILURE);
    }

    int files = files_init(argv[2], file_storage);
    if (files == -1) { 
        exit(EXIT_FAILURE);
    }

    while (1) {
        client_t *client = malloc(sizeof(client_t));
        if (!client) {
            perror("malloc");
            continue;
        } 

        // TODO: Accept clients 
    }

    return 1;
}

// TODO: Test
/*
 * Intializes the listening socket to serve clients
 */
int socket_init(char *port_num){
    struct addrinfo hint, *info_list, *info;
    int error, sock;

    memset (&hint, 0, sizeof (struct addrinfo));
    hint.ai_family   = AF_UNSPEC;     // IPv4 or IPv6
    hint.ai_socktype = SOCK_STREAM;   // TCP
    hint.ai_flags    = AI_PASSIVE;    // listen socket

    error = getaddrinfo (NULL, port_num, &hint, &info_list);
    if (error) {
        fprintf (stderr, "getaddrinfo: %s\n", gai_strerror (error));
        return -1;
    }

    for (info = info_list; info != NULL; info = info->ai_next) {
        sock = socket (info->ai_family, info->ai_socktype, info->ai_protocol);
        if (sock == -1) continue;

        if (bind (sock, info->ai_addr, info->ai_addrlen)) {   // attach to our port
            close (sock);
            continue;
        }
        if (listen (sock, 8)) {                      // start queuing requests
            close (sock);
            continue;
        }
        break;                                                // success
    }

    freeaddrinfo (info_list);
    if (info == NULL) {
        fprintf (stderr, "Could not bind\n");
        return -1;
    }
    return sock;
}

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
            file_t curr_file = {file_name, PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, PTHREAD_COND_INITIALIZER};
            file_storage_t new_file = {curr_file, NULL};
            if(file_storage == NULL) {
                file_storage = &new_file;
            } 
            else {
                file_storage->next = &new_file;
                file_storage = file_storage->next;
            }
        }
    }
    return 1;
}

// TODO: Make sure this actually works
/*
 * After a client hits newline, split the message into arguments
 */
int parse_args(char *cmd_buf, arraylist_t *args){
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

// TODO
/*
 * Takes in the arguments and runs the command given
 */
int run_cmd(arraylist_t *args){
    return 1;
}

int is_cmd(char *cmd) { 
    if (strcmp(cmd, "LI") == 0) {
        return 1;
    }
    else if (strcmp(cmd, "OP") == 0) {
        return 1;
    }
    else if (strcmp(cmd, "CL") == 0) {
        return 1;
    }
    else if (strcmp(cmd, "RE") == 0) {
        return 1;
    }
    else if (strcmp(cmd, "WR") == 0) {
        return 1;
    }
    else {
        return 0;
    }
}

// TODO: Client handling
/*
 * Handles client messages
 */
void *client_thread(void *arg) {

}