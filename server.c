#include "server.h"
#include "queue.h"
#include "key_list.h"
#include "handler.h"

/**
 * @brief Global list of connections
 */
QUEUE_PTR conn_queue = NULL;

/**
 * @brief Global list of threads
 */
KEY_LIST_PTR thread_list = NULL;

/**
 * @brief Global server default values
 */
SERVER_DEFAULTS defaults = {
    .port = PORT,
    .max_threads = MAX_THREADS,
    .wait_timeout = NO_CONN_TIMEOUT,
    .no_act_timeout = NO_ACT_TIMEOUT
};
SERVER_DEFAULTS_PTR defaults_ptr = &defaults;

pthread_mutex_t lock;
bool done = false;
char msg[100];

#define SERVER_START_MSG "Server starts!"
#define STARTUP_FAILED_MSG "Server initialization failed!"
#define LISTENER_SOCK_FAILED_MSG "Listener socket creation failed!"
#define SOCKET_BIND_FAILED_MSG "Socket bind failed!"
#define SOCKET_PASSIVE_MODE_FAILED_MSG "Socket to passive mode failed!"
#define LISTENER_SUCCESS_MSG "Listening on port"
#define THREAD_MEM_ALLOC_FAILED_MSG "Memory allocation for thread management node failed!"
#define THREAD_SUCCESS_MSG "Creating thread with key"
#define CLEANING_UP_SOCKETS_MSG "Cleaning up sockets"
#define CLEANING_UP_THREADS_MSG "Cleaning up threads"
#define SERVER_STOP_MSG "Server stops!"


/**
 * @brief Start the server
 */
int main(int argc, char *argv[]) {
    signal(SIGINT, signal_handler);

    struct sockaddr_in server_address, client_address;
    int sockfd, connfd;
    socklen_t client_size;
    int i = 0;

    log_message(SERVER_START_MSG);

    if (!initialise()) {
        log_message(STARTUP_FAILED_MSG);
        exit(1);
    }

    /* 1. Create socket */
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) {
        log_message(LISTENER_SOCK_FAILED_MSG);
        exit(2);
    }

    bzero(&server_address, sizeof(server_address));

    /* 2. Bind socket to server address */
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons(defaults_ptr->port);

    if (bind(sockfd, (SOCKADDR_PTR)&server_address, sizeof(server_address)) != 0) {
        log_message(SOCKET_BIND_FAILED_MSG);
        exit(3);
    }

    fcntl(sockfd, F_SETFL, O_NONBLOCK);

    /* 3. Socket to passive mode, listen for connections */
    if (listen(sockfd, 5) != 0) {
        log_message(SOCKET_PASSIVE_MODE_FAILED_MSG);
        exit(4);
    }

    snprintf(&msg[0], sizeof(msg), "%s %d", LISTENER_SUCCESS_MSG, defaults_ptr->port);
    log_message(msg);

    /* 4. Accept connections from client */
    while (!done) {
        client_size = sizeof(client_address);
        connfd = accept(sockfd, (SOCKADDR_PTR)&client_address, &client_size);

        /* 5. Add the connection to the queue */
        if ((connfd > 0) && (conn_queue != NULL)) {
            HANDLER_PARAMS_PTR gci = get_client_info(connfd, client_address);
            if (enqueue(conn_queue, gci)) {
                log_message("Stored client connection");
            } else {
                log_message("Couldn\'t store connection... Closing socket");
                close(connfd);
            }
        }

        /* 5a. Get next connection and start a thread */
        if (!is_key_list_full(thread_list) && queue_size(conn_queue) > 0) {
            HANDLER_PARAMS_PTR client_conn = (HANDLER_PARAMS_PTR)dequeue(conn_queue);
            if (client_conn->connfd < 0) {
                continue;
            }

            THREAD_MANAGEMENT_PTR t = (THREAD_MANAGEMENT_PTR)malloc(sizeof(THREAD_MANAGEMENT));
            if (t == NULL) {
                log_message(THREAD_MEM_ALLOC_FAILED_MSG);
            } else {
                int key = add_key_list_node(thread_list, t);
                t->key = client_conn->thread_key = key;
                snprintf(&msg[0], sizeof(msg), "%s %d", THREAD_SUCCESS_MSG, key);
                log_message(msg);
                pthread_create(&t->thread_id, NULL, client_handler, client_conn);
            }
        }

        /* 5b. Check for timed-out sockets and close them */
        if ((conn_queue != NULL) && (queue_size(conn_queue) > 0)) {
            process_queue(conn_queue, time_out_socket_connection);
        }
    }

    /* 6. Close any open client sockets, wait for all threads to finish, */
    log_message(CLEANING_UP_SOCKETS_MSG);
    process_queue(conn_queue, cleanup_socket_connections);
    destroy_queue(conn_queue);

    log_message(CLEANING_UP_THREADS_MSG);
    process_key_list(thread_list, cleanup_threads);
    destroy_key_list(thread_list);

    /* 7. Clean up server listener socket */
    close(sockfd);

    log_message(SERVER_STOP_MSG);
    return 0;
}


bool cleanup_socket_connections(void *p) {
    HANDLER_PARAMS_PTR client_conn = (HANDLER_PARAMS_PTR)p;
    if (client_conn->connfd > 0) {
        close(client_conn->connfd);
    }
    return false;
}


bool time_out_socket_connection(void *p) {
    HANDLER_PARAMS_PTR client_conn = (HANDLER_PARAMS_PTR)p;
    if (client_conn->connfd < 0) {
        return false;
    }

    time_t now = time(NULL);
    int v = now - client_conn->start;
    if (v >= defaults_ptr->wait_timeout) {
        printf("Timing out socket (%d) - duration %d seconds\n", client_conn->connfd, v);
        close(client_conn->connfd);
        client_conn->connfd = -1;
        return true;
    }
    return false;
}


bool cleanup_threads(void *p) {
    THREAD_MANAGEMENT_PTR t_ptr = (THREAD_MANAGEMENT_PTR)p;
    pthread_join(t_ptr->thread_id, NULL);
    return false;
}


HANDLER_PARAMS_PTR get_client_info(int connfd, struct sockaddr_in client_address) {
    HANDLER_PARAMS_PTR p = (HANDLER_PARAMS_PTR)malloc(sizeof(HANDLER_PARAMS));
    if (p != NULL) {
        p->connfd = connfd;
        p->client_address = client_address;
        p->start = time(NULL);
    }
    return p;
}


bool initialise() {
    int i;

    if (pthread_mutex_init(&lock, NULL) != 0) {
        printf("Mutex initialisation failed!");
        return false;
    }

    thread_list = create_new_key_list(defaults_ptr->max_threads, &lock);

    conn_queue = create_new_queue();

    return true;
}


void signal_handler(int signal) {
    done = true;
}

void log_message(const char *message) {
    time_t now = time(NULL);
    struct tm *local_time = localtime(&now);
    char time_str[20];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", local_time);
    printf("[%s] %s\n", time_str, message);
}