#include <stdlib.h>
#include <stdio.h>
#include "../queue.h"

bool process_queue_callback(void *data);
int test_create_queue();
int test_queue_size();
int test_add_node_to_queue();
int test_remove_node_from_queue();
int test_remove_node_from_empty_queue();
int test_process_queue();

#define TEST_ASSERT(condition) \
    if (condition) { \
        printf("Test failed: %s, line %d\n", __FILE__, __LINE__); \
        return 1; \
    }
