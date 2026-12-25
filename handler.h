#ifndef HANDLER_H
#define HANDLER_H

#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include "key_list.h"


struct handler_params {
    int thread_key;
    int connfd;
    struct sockaddr_in client_address;
    time_t start;
};

#define HANDLER_PARAMS struct handler_params
#define HANDLER_PARAMS_PTR struct handler_params *

void *client_handler(void *parameters);

#endif
