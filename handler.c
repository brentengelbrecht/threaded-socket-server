#include "handler.h"
#include "server.h"

extern KEY_LIST_PTR thread_list;


#define NO_ACTIVITY_TIMEOUT_MSG "No-activity timeout; closing socket and ending thread"


void *client_handler(void *parameters) {
    THREAD_MANAGEMENT_PTR t_data;
    KEY_LIST_NODE_PTR t_ptr;

    /**
     * @brief Set up the thread
     */
    time_t last_traffic = time(NULL);

    HANDLER_PARAMS_PTR p = (HANDLER_PARAMS_PTR)parameters;
    struct sockaddr_in *addr_in = (struct sockaddr_in *)&p->client_address;
    char *ip = inet_ntoa(addr_in->sin_addr);

    t_ptr = (KEY_LIST_NODE_PTR)find_key_list_node(thread_list, p->thread_key);
    if (t_ptr != NULL) {
        t_data = (THREAD_MANAGEMENT_PTR)t_ptr->data;
        printf("\tNew Thread (key %d) - thread_id %ld (Total threads %d)\n", t_data->key, pthread_self(), get_key_list_size(thread_list));
        printf("\t\tNew connection: client ip %s, port %d\n", ip, addr_in->sin_port);
    }


    /* 
       -------------------------------
       START thread-specific work here
       -------------------------------
    */
    while (true) {
        sleep(SLEEP);

        if ((time(NULL) - last_traffic) >= defaults_ptr->no_act_timeout) {
            log_message(NO_ACTIVITY_TIMEOUT_MSG);
            break;
        }
    }
    /* 
       --------------------------------
       FINISH thread-specific work here
       --------------------------------
    */


    /**
     * @brief Clean up the thread
     */
    close(p->connfd);

    printf("Exiting Thread (key %d) - thread_id %ld\n", t_data->key, t_data->thread_id);

    free(parameters);

    remove_key_list_node(thread_list, t_data->key);

    pthread_detach(pthread_self());
    pthread_exit(NULL);
}
