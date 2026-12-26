#include "queue_test.h"

typedef struct {
    int visited_values[3];
    int visited_count;
    bool overflow;
} PROCESS_QUEUE_TEST_DATA;

typedef struct {
    int value;
    bool stop_processing;
    PROCESS_QUEUE_TEST_DATA *state;
} PROCESS_QUEUE_TEST_PAYLOAD;

typedef struct {
    int tests_run;
    int failures;
} TEST_RESULTS;

static void run_test(TEST_RESULTS *results, const char *test_name, int (*test_fn)(void)) {
    results->tests_run++;
    if (test_fn() != 0) {
        results->failures++;
        printf("Test failed: %s\n", test_name);
    }
}

int main() {
    TEST_RESULTS results = {0, 0};

    run_test(&results, "test_create_queue", test_create_queue);
    run_test(&results, "test_queue_size", test_queue_size);
    run_test(&results, "test_add_node_to_queue", test_add_node_to_queue);
    run_test(&results, "test_remove_node_from_queue", test_remove_node_from_queue);
    run_test(&results, "test_remove_node_from_empty_queue", test_remove_node_from_empty_queue);
    run_test(&results, "test_process_queue", test_process_queue);

    printf("Tests run: %d, Failures: %d\n", results.tests_run, results.failures);
    return results.failures == 0 ? 0 : 1;
}

int test_create_queue() {
    // act
    QUEUE_PTR q = create_new_queue();

    // assert
    if (q == NULL) {
        printf("Failed to create queue\n");
        return 1;
    }

    if (queue_size(q) != 0) {
        printf("Queue size is not 0 after creation\n");
        destroy_queue(q);
        return 1;
    }
    if (q->head != NULL) {
        printf("Queue head is not NULL after creation\n");
        destroy_queue(q);
        return 1;
    }
    if (q->tail != NULL) {
        printf("Queue tail is not NULL after creation\n");
        destroy_queue(q);
        return 1;
    }
 
    // cleanup
    destroy_queue(q);
    return 0;
}

int test_queue_size() {
    // act
    QUEUE_PTR q = create_new_queue();

    if (q == NULL) {
        printf("Failed to create queue\n");
        return 1;
    }

    // assert
    if (queue_size(q) != 0) {
        printf("Queue size is not 0 after creation\n");
        destroy_queue(q);
        return 1;
    }
 
    // cleanup
    destroy_queue(q);
    return 0;
}

int test_add_node_to_queue() {
    // arrange
    QUEUE_NODE_PTR n = (QUEUE_NODE_PTR)malloc(sizeof(QUEUE_NODE));
    if (n == NULL) {
        printf("Failed to create queue node\n");
        return 1;
    }
 
    // act
    QUEUE_PTR q = create_new_queue();
    if (q == NULL) {
        printf("Failed to create queue\n");
        free(n);
        return 1;
    }
 
    // act / assert
    if (!enqueue(q, n)) {
        printf("Failed to enqueue node\n");
        free(n);
        destroy_queue(q);
        return 1;
    }
 
    if (queue_size(q) != 1) {
        printf("Queue size is not 1 after enqueue\n");
        destroy_queue(q);
        return 1;
    }
 
    // cleanup
    destroy_queue(q);
    return 0;
}

int test_remove_node_from_queue() {
    // arrange
    QUEUE_NODE_PTR n1 = (QUEUE_NODE_PTR)malloc(sizeof(QUEUE_NODE));
    if (n1 == NULL) {
        printf("Failed to create first queue node\n");
        return 1;
    }
 
    QUEUE_NODE_PTR n2 = (QUEUE_NODE_PTR)malloc(sizeof(QUEUE_NODE));
    if (n2 == NULL) {
        printf("Failed to create second queue node\n");
        free(n1);
        return 1;
    }
 
    QUEUE_PTR q = create_new_queue();
    if (q == NULL) {
        printf("Failed to create queue\n");
        free(n1);
        free(n2);
        return 1;
    }
 
    if (!enqueue(q, n1)) {
        printf("Failed to enqueue first node\n");
        free(n1);
        free(n2);
        destroy_queue(q);
        return 1;
    }
 
    if (!enqueue(q, n2)) {
        printf("Failed to enqueue second node\n");
        free(n2);
        destroy_queue(q);
        return 1;
    }

    // act
    QUEUE_NODE_PTR f = dequeue(q);
    if (f != n1) {
        printf("Failed to dequeue (first node)\n");
        free(f);
        destroy_queue(q);
        return 1;
    }
    free(f);
 
    // assert
    if (queue_size(q) != 1) {
        printf("Queue size is not 1 after first dequeue\n");
        destroy_queue(q);
        return 1;
    }
 
    // act
    QUEUE_NODE_PTR i = dequeue(q);
    if (i != n2) {
        printf("Failed to dequeue (second node)\n");
        free(i);
        destroy_queue(q);
        return 1;
    }
    free(i);
 
    // assert
    if (queue_size(q) != 0) {
        printf("Queue size is not 0 after second dequeue\n");
        destroy_queue(q);
        return 1;
    }

    if (q->head != NULL) {
        printf("Queue head is not NULL after second dequeue\n");
        destroy_queue(q);
        return 1;
    }
    if (q->tail != NULL) {
        printf("Queue tail is not NULL after second dequeue\n");
        destroy_queue(q);
        return 1;
    }
 
    // cleanup
    destroy_queue(q);
    return 0;
}

int test_remove_node_from_empty_queue() {
    // arrange
    QUEUE_PTR q = create_new_queue();
    if (q == NULL) {
        printf("Failed to create queue\n");
        return 1;
    }

    // act
    QUEUE_NODE_PTR f = dequeue(q);

    //assert
    if (f != NULL) {
        printf("Dequeue returned a non-NULL value from an empty queue\n");
        free(f);
        destroy_queue(q);
        return 1;
    }
 
    if (q->head != NULL) {
        printf("Queue head is not NULL after dequeue from empty queue\n");
        destroy_queue(q);
        return 1;
    }
    if (q->tail != NULL) {
        printf("Queue tail is not NULL after dequeue from empty queue\n");
        destroy_queue(q);
        return 1;
    }
    if (queue_size(q) != 0) {
        printf("Queue size is not 0 after dequeue from empty queue\n");
        destroy_queue(q);
        return 1;
    }

    // cleanup
    destroy_queue(q);
    return 0;
}

int test_process_queue() {
    QUEUE_PTR q = create_new_queue();
    if (q == NULL) {
        printf("Failed to create queue\n");
        return 1;
    }

    PROCESS_QUEUE_TEST_DATA state = {{0}, 0, false};
    PROCESS_QUEUE_TEST_PAYLOAD *payloads[3] = {NULL, NULL, NULL};
    const int expected_visited_values[] = {1, 2};
    const int expected_queue_values[] = {1, 2, 3};
    int result = 1;

    for (int i = 0; i < 3; i++) {
        payloads[i] = (PROCESS_QUEUE_TEST_PAYLOAD *)malloc(sizeof(PROCESS_QUEUE_TEST_PAYLOAD));
        if (payloads[i] == NULL) {
            printf("Failed to create queue payload\n");
            goto cleanup;
        }
        payloads[i]->value = i + 1;
        payloads[i]->stop_processing = (i == 1);
        payloads[i]->state = &state;
    }

    for (int i = 0; i < 3; i++) {
        if (!enqueue(q, payloads[i])) {
            printf("Failed to enqueue queue payload\n");
            goto cleanup;
        }
        payloads[i] = NULL;
    }

    process_queue(q, process_queue_callback);

    if (state.overflow || state.visited_count != 2 ||
        state.visited_values[0] != expected_visited_values[0] ||
        state.visited_values[1] != expected_visited_values[1]) {
        printf("process_queue did not stop after visiting the expected items\n");
        goto cleanup;
    }

    if (queue_size(q) != 3) {
        printf("process_queue changed the queue size\n");
        goto cleanup;
    }

    for (int i = 0; i < 3; i++) {
        PROCESS_QUEUE_TEST_PAYLOAD *payload = (PROCESS_QUEUE_TEST_PAYLOAD *)dequeue(q);
        if (payload == NULL) {
            printf("Queue item missing after process_queue\n");
            goto cleanup;
        }
        if (payload->value != expected_queue_values[i]) {
            printf("Queue contents changed after process_queue\n");
            free(payload);
            goto cleanup;
        }
        free(payload);
    }

    if (queue_size(q) != 0) {
        printf("Queue size is not 0 after draining processed queue\n");
        goto cleanup;
    }

    result = 0;

cleanup:
    for (int i = 0; i < 3; i++) {
        free(payloads[i]);
    }
    destroy_queue(q);
    return result;
}

bool process_queue_callback(void *data) {
    if (data == NULL) {
        return true;
    }
    PROCESS_QUEUE_TEST_PAYLOAD *payload = (PROCESS_QUEUE_TEST_PAYLOAD *)data;
    PROCESS_QUEUE_TEST_DATA *state = payload->state;
    if (state->visited_count < 3) {
        state->visited_values[state->visited_count] = payload->value;
    } else {
        state->overflow = true;
    }
    state->visited_count++;
    return payload->stop_processing;
}