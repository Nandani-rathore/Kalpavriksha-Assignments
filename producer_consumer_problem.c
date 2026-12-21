#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int N, P, C, S;

// N = total no of elements 
// p = number of producer
// c = number of consumer
// s = buffer capacity

int *input;

int totalConsumed = 0;
long long sum = 0;

int producers_done = 0;



struct Buffer {

    int *arr;

    int front;
    int rear;
    int count;
    int capacity;

    pthread_mutex_t mutex;

    pthread_cond_t not_full;
    pthread_cond_t not_empty;

};
struct Buffer *buffer;

void initializeBuffer(int capacity) {

    buffer = (struct Buffer *)malloc(sizeof(struct Buffer));

    if (buffer == NULL) {
        printf("Memory allocation failed\n");
        exit(1);
    }

    buffer->capacity = capacity;

    buffer->arr = (int *)malloc(capacity * sizeof(int));

    if (buffer->arr == NULL) {
        printf("Memory allocation failed\n");
        exit(1);
    }

    buffer->front = 0;
    buffer->rear = 0;
    buffer->count = 0;

    pthread_mutex_init(&buffer->mutex, NULL);

    pthread_cond_init(&buffer->not_full, NULL);
    pthread_cond_init(&buffer->not_empty, NULL);
}

void insert(int value) {

    pthread_mutex_lock(&buffer->mutex);

    while (buffer->count == buffer->capacity) {
        pthread_cond_wait(&buffer->not_full, &buffer->mutex);
    }

    buffer->arr[buffer->rear] = value;

    buffer->rear = (buffer->rear + 1) % buffer->capacity;

    buffer->count++;

    pthread_cond_signal(&buffer->not_empty);

    pthread_mutex_unlock(&buffer->mutex);
}

int removeItem() {

    int value;

    pthread_mutex_lock(&buffer->mutex);

    while (buffer->count == 0 && producers_done < P) {
        pthread_cond_wait(&buffer->not_empty, &buffer->mutex);
    }

    // All producers finished and buffer is empty
    if (buffer->count == 0 && producers_done == P) {
        pthread_mutex_unlock(&buffer->mutex);
        return -1;
    }

    // Remove value
    value = buffer->arr[buffer->front];

    buffer->front = (buffer->front + 1) % buffer->capacity;

    buffer->count--;

    // Update statistics
    totalConsumed++;
    sum += value;

    pthread_cond_signal(&buffer->not_full);

    pthread_mutex_unlock(&buffer->mutex);

    return value;
}

void *produce(void *arg) {

    int id = *(int *)arg;

    int start = id * N / P;
    int end = (id + 1) * N / P;

    for (int i = start; i < end; i++) {
        insert(input[i]);
    }

    pthread_mutex_lock(&buffer->mutex);

    producers_done++;

    pthread_cond_broadcast(&buffer->not_empty);

    pthread_mutex_unlock(&buffer->mutex);

    return NULL;
}

void *consume(void *arg) {

    while (1) {

        int value = removeItem();

        if (value == -1) {
            break;
        }
    }

    return NULL;
}

void destroyBuffer() {

    free(buffer->arr);

    pthread_mutex_destroy(&buffer->mutex);

    pthread_cond_destroy(&buffer->not_full);

    pthread_cond_destroy(&buffer->not_empty);

    free(buffer);
}

int main() {

    scanf("%d %d %d %d", &N, &P, &C, &S);

    input = (int *)malloc(N * sizeof(int));

    for (int i = 0; i < N; i++) {
        scanf("%d", &input[i]);
    }

    initializeBuffer(S);

    pthread_t producers[P];
    pthread_t consumers[C];

    int producer_ids[P];
    int consumer_ids[C];

    // Create producer threads
    for (int i = 0; i < P; i++) {

        producer_ids[i] = i;

        pthread_create(&producers[i], NULL, produce, &producer_ids[i]);
    }

    // Create consumer threads
    for (int i = 0; i < C; i++) {

        consumer_ids[i] = i;

        pthread_create(&consumers[i], NULL, consume, &consumer_ids[i]);
    }

    // Join producer threads
    for (int i = 0; i < P; i++) {
        pthread_join(producers[i], NULL);
    }

    // Join consumer threads
    for (int i = 0; i < C; i++) {
        pthread_join(consumers[i], NULL);
    }

    printf("Total Consumed: %d\n", totalConsumed);
    printf("Sum: %lld\n", sum);

    destroyBuffer();

    free(input);

    return 0;
}