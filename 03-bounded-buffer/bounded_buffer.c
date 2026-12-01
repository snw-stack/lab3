#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAPACITY 3
#define PRODUCERS 2
#define CONSUMERS 2
#define ITEMS_PER_PRODUCER 5

struct buffer {
    int items[CAPACITY];
    int head;
    int tail;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
};

struct worker {
    int id;
    int consumed;
};

static struct buffer queue = {
    .mutex = PTHREAD_MUTEX_INITIALIZER,
    .not_empty = PTHREAD_COND_INITIALIZER,
    .not_full = PTHREAD_COND_INITIALIZER
};

static void put(int value)
{
    pthread_mutex_lock(&queue.mutex);
    while (queue.count == CAPACITY)
        pthread_cond_wait(&queue.not_full, &queue.mutex);

    queue.items[queue.tail] = value;
    queue.tail = (queue.tail + 1) % CAPACITY;
    ++queue.count;
    pthread_cond_signal(&queue.not_empty);
    pthread_mutex_unlock(&queue.mutex);
}

static int take(void)
{
    pthread_mutex_lock(&queue.mutex);
    while (queue.count == 0)
        pthread_cond_wait(&queue.not_empty, &queue.mutex);

    int value = queue.items[queue.head];
    queue.head = (queue.head + 1) % CAPACITY;
    --queue.count;
    pthread_cond_signal(&queue.not_full);
    pthread_mutex_unlock(&queue.mutex);
    return value;
}

static void *produce(void *argument)
{
    struct worker *worker = argument;
    for (int i = 1; i <= ITEMS_PER_PRODUCER; ++i) {
        int value = worker->id * 100 + i;
        put(value);
        printf("producer %d: %d\n", worker->id, value);
    }
    return NULL;
}

static void *consume(void *argument)
{
    struct worker *worker = argument;
    for (;;) {
        int value = take();
        if (value == -1)
            break;
        ++worker->consumed;
        printf("consumer %d: %d\n", worker->id, value);
    }
    return NULL;
}

static void start_thread(pthread_t *thread, void *(*function)(void *),
                         struct worker *worker)
{
    int error = pthread_create(thread, NULL, function, worker);
    if (error != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(error));
        exit(1);
    }
}

int main(void)
{
    pthread_t producers[PRODUCERS];
    pthread_t consumers[CONSUMERS];
    struct worker producer_data[PRODUCERS] = {{1, 0}, {2, 0}};
    struct worker consumer_data[CONSUMERS] = {{1, 0}, {2, 0}};

    for (int i = 0; i < CONSUMERS; ++i)
        start_thread(&consumers[i], consume, &consumer_data[i]);
    for (int i = 0; i < PRODUCERS; ++i)
        start_thread(&producers[i], produce, &producer_data[i]);

    for (int i = 0; i < PRODUCERS; ++i)
        pthread_join(producers[i], NULL);
    for (int i = 0; i < CONSUMERS; ++i)
        put(-1);
    for (int i = 0; i < CONSUMERS; ++i)
        pthread_join(consumers[i], NULL);

    int total = 0;
    for (int i = 0; i < CONSUMERS; ++i)
        total += consumer_data[i].consumed;
    printf("consumed: %d/%d\n", total, PRODUCERS * ITEMS_PER_PRODUCER);
    return total == PRODUCERS * ITEMS_PER_PRODUCER ? 0 : 1;
}
