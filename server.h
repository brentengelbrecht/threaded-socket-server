#ifndef SERVER_H
#define SERVER_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include "handler.h"


/****************************************************************************************************/
#define PORT 9016           /* Port to listen on for server connections                             */
#define MAX_THREADS 2       /* Maximum number of threads to use                                     */
#define SLEEP 1             /* Maximum time to put client thread to sleep                           */
#define NO_CONN_TIMEOUT 10  /* Number of seconds to wait for a thread before closing the connection */
#define NO_ACT_TIMEOUT 05   /* Number of seconds with no traffic before closing the connection      */
/****************************************************************************************************/


#define SOCKADDR_PTR struct sockaddr *

HANDLER_PARAMS_PTR get_client_info(int connfd, struct sockaddr_in client_address);


/**
 * @brief Structure to hold server defaults
 */
struct server_defaults {
    int port, max_threads, wait_timeout, no_act_timeout;
};

#define SERVER_DEFAULTS struct server_defaults
#define SERVER_DEFAULTS_PTR struct server_defaults *

extern SERVER_DEFAULTS defaults;
extern SERVER_DEFAULTS_PTR defaults_ptr;


/**
 * @brief Structure to hold thread management information
 */
struct thread_management {
    int key;
    pthread_t thread_id;
};

#define THREAD_MANAGEMENT struct thread_management
#define THREAD_MANAGEMENT_PTR struct thread_management *


/**
 * @brief Function prototypes
 */
bool initialise();
bool cleanup_socket_connections(void *p);
bool time_out_socket_connection(void *p);
bool cleanup_threads(void *p);
void signal_handler(int);
void log_message(const char *message);

#endif
