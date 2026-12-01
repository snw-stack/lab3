#include <pthread.h>
#include <stdio.h>
#include <string.h>

struct job {
    int first;
    int last;
    long sum;
};

static void *add_range(void *argument)
{
    struct job *job = argument;
    job->sum = 0;

    for (int number = job->first; number <= job->last; ++number)
        job->sum += number;

    return NULL;
}

int main(void)
{
    struct job jobs[2] = {{1, 50, 0}, {51, 100, 0}};
    pthread_t threads[2];
    int created = 0;

    for (int i = 0; i < 2; ++i) {
        int error = pthread_create(&threads[i], NULL, add_range, &jobs[i]);
        if (error != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(error));
            break;
        }
        ++created;
    }

    for (int i = 0; i < created; ++i) {
        int error = pthread_join(threads[i], NULL);
        if (error != 0) {
            fprintf(stderr, "pthread_join: %s\n", strerror(error));
            return 1;
        }
    }

    if (created != 2)
        return 1;

    printf("1-50: %ld\n", jobs[0].sum);
    printf("51-100: %ld\n", jobs[1].sum);
    printf("total: %ld\n", jobs[0].sum + jobs[1].sum);
    return 0;
}
