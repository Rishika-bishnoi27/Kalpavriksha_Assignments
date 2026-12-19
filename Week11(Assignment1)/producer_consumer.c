#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define MAX_ELEMENTS 100000
#define MAX_THREADS 10
#define MAX_CAPACITY 1000

typedef struct {
    int *items;
    int first;
    int last;
} ProducerTask;

typedef struct {
    int count;
    long long sum;
} ConsumerResult;

static int *buffer = NULL;
static int capacity = 0;
static int front = 0;
static int rear = 0;
static int count = 0;
static int total_items = 0;
static int taken_items = 0;
static int stop_flag = 0;
static pthread_mutex_t lock;
static pthread_cond_t not_full;
static pthread_cond_t not_empty;

int initializeBuffer(int size) {
    buffer = malloc(size * sizeof(int));
    if (buffer == NULL) {
        return -1;
    }
    capacity = size;
    front = 0;
    rear = 0;
    count = 0;
    taken_items = 0;
    stop_flag = 0;

    if (pthread_mutex_init(&lock, NULL) != 0) {
        free(buffer);
        buffer = NULL;
        return -1;
    }
    if (pthread_cond_init(&not_full, NULL) != 0) {
        pthread_mutex_destroy(&lock);
        free(buffer);
        buffer = NULL;
        return -1;
    }
    if (pthread_cond_init(&not_empty, NULL) != 0) {
        pthread_cond_destroy(&not_full);
        pthread_mutex_destroy(&lock);
        free(buffer);
        buffer = NULL;
        return -1;
    }
    return 0;
}

int insert(int value) {
    pthread_mutex_lock(&lock);
    while (count == capacity && !stop_flag) {
        pthread_cond_wait(&not_full, &lock);
    }
    if (stop_flag) {
        pthread_mutex_unlock(&lock);
        return -1;
    }
    buffer[rear] = value;
    rear = (rear + 1) % capacity;
    count++;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&lock);
    return 0;
}

/* Named removeItem instead of remove() to avoid clashing with stdio.h's remove(). */
int removeItem(void) {
    pthread_mutex_lock(&lock);
    while (count == 0 && taken_items < total_items && !stop_flag) {
        pthread_cond_wait(&not_empty, &lock);
    }
    if (stop_flag || count == 0) {
        pthread_mutex_unlock(&lock);
        return -1;
    }
    int value = buffer[front];
    front = (front + 1) % capacity;
    count--;
    taken_items++;
    pthread_cond_signal(&not_full);
    if (taken_items == total_items) {
        pthread_cond_broadcast(&not_empty);
    }
    pthread_mutex_unlock(&lock);
    return value;
}

void stopAll(void) {
    pthread_mutex_lock(&lock);
    stop_flag = 1;
    pthread_cond_broadcast(&not_full);
    pthread_cond_broadcast(&not_empty);
    pthread_mutex_unlock(&lock);
}

void destroyBuffer(void) {
    pthread_cond_destroy(&not_empty);
    pthread_cond_destroy(&not_full);
    pthread_mutex_destroy(&lock);
    free(buffer);
    buffer = NULL;
}

void *produce(void *arg) {
    ProducerTask *task = (ProducerTask *)arg;
    for (int index = task->first; index < task->last; index++) {
        if (insert(task->items[index]) != 0) {
            break;
        }
    }
    return NULL;
}

void *consume(void *arg) {
    ConsumerResult *result = (ConsumerResult *)arg;
    while (1) {
        int value = removeItem();
        if (value < 0) {
            break;
        }
        result->count++;
        result->sum += value;
    }
    return NULL;
}

int main(void) {
    int total, producer_count, consumer_count, size;

    if (scanf("%d %d %d %d", &total, &producer_count, &consumer_count, &size) != 4) {
        fprintf(stderr, "Invalid input\n");
        return 1;
    }
    if (total < 1 || total > MAX_ELEMENTS ||
        producer_count < 1 || producer_count > MAX_THREADS ||
        consumer_count < 1 || consumer_count > MAX_THREADS ||
        size < 1 || size > MAX_CAPACITY) {
        fprintf(stderr, "Input values out of range\n");
        return 1;
    }

    int *items = malloc(total * sizeof(int));
    if (items == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }
    for (int index = 0; index < total; index++) {
        if (scanf("%d", &items[index]) != 1 || items[index] <= 0) {
            fprintf(stderr, "Elements must be positive integers\n");
            free(items);
            return 1;
        }
    }

    total_items = total;
    if (initializeBuffer(size) != 0) {
        fprintf(stderr, "Buffer initialization failed\n");
        free(items);
        return 1;
    }

    pthread_t producers[MAX_THREADS];
    pthread_t consumers[MAX_THREADS];
    ProducerTask tasks[MAX_THREADS];
    ConsumerResult results[MAX_THREADS] = {{0, 0}};
    int started_producers = 0;
    int started_consumers = 0;
    int failed = 0;

    for (int consumer_id = 0; consumer_id < consumer_count; consumer_id++) {
        if (pthread_create(&consumers[consumer_id], NULL, consume, &results[consumer_id]) != 0) {
            failed = 1;
            stopAll();
            break;
        }
        started_consumers++;
    }

    int share = total / producer_count;
    int extra = total % producer_count;
    int start = 0;
    for (int producer_id = 0; !failed && producer_id < producer_count; producer_id++) {
        int length = share + (producer_id < extra ? 1 : 0);
        if (length == 0) {
            continue;
        }
        tasks[producer_id].items = items;
        tasks[producer_id].first = start;
        tasks[producer_id].last = start + length;
        start += length;
        if (pthread_create(&producers[producer_id], NULL, produce, &tasks[producer_id]) != 0) {
            failed = 1;
            stopAll();
            break;
        }
        started_producers++;
    }

    for (int producer_id = 0; producer_id < started_producers; producer_id++) {
        pthread_join(producers[producer_id], NULL);
    }
    for (int consumer_id = 0; consumer_id < started_consumers; consumer_id++) {
        pthread_join(consumers[consumer_id], NULL);
    }

    int total_consumed = 0;
    long long total_sum = 0;
    for (int consumer_id = 0; consumer_id < started_consumers; consumer_id++) {
        total_consumed += results[consumer_id].count;
        total_sum += results[consumer_id].sum;
    }

    destroyBuffer();
    free(items);

    if (failed) {
        fprintf(stderr, "Thread creation failed\n");
        return 1;
    }

    printf("Total elements consumed: %d\n", total_consumed);
    printf("Sum of elements: %lld\n", total_sum);
    return 0;
}