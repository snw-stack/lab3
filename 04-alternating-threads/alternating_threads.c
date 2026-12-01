#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t turn_changed = PTHREAD_COND_INITIALIZER;
static int child_turn = 1;
static int repetitions = 5;

static void print_messages(int is_child)
{
    for (int i = 0; i < repetitions; ++i) {
        pthread_mutex_lock(&mutex);
        while (child_turn != is_child)
            pthread_cond_wait(&turn_changed, &mutex);

        sleep(1);
        puts(is_child ? "hello child" : "hello parent");
        fflush(stdout);
        child_turn = !child_turn;
        pthread_cond_signal(&turn_changed);
        pthread_mutex_unlock(&mutex);
    }
}

static void *child_main(void *argument)
{
    (void)argument;
    print_messages(1);
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc > 2) {
        fprintf(stderr, "usage: %s [repetitions]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        char *end;
        long value = strtol(argv[1], &end, 10);
        if (*argv[1] == '\0' || *end != '\0' || value < 1 || value > 1000) {
            fprintf(stderr, "repetitions must be between 1 and 1000\n");
            return 1;
        }
        repetitions = (int)value;
    }

    pthread_t child;
    int error = pthread_create(&child, NULL, child_main, NULL);
    if (error != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(error));
        return 1;
    }

    print_messages(0);
    error = pthread_join(child, NULL);
    if (error != 0) {
        fprintf(stderr, "pthread_join: %s\n", strerror(error));
        return 1;
    }
    return 0;
}
