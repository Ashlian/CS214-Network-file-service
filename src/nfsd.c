#include "nfsd.h"

int main(int argc, char **argv) {
    char *endptr;
    file_storage_t file_storage;
    int status = server_init(strtol(argv[1], &endptr, 10), argv[2], &file_storage);
    return 1;
}

// TODO 
/*
* 
*/
int server_init(int port_num, char *dir, file_storage_t *file_storage){
    return 1;
}

// TODO
/*
*
*/
int parse_args(char *cmd_buf, char **argv){
    return 1;
}

// TODO
/*
*
*/
int run_cmd(char **argv){
    return 1;
}