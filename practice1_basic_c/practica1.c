#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_THR 4

typedef struct {
    int thread_n;
} th_Args;

void *ThreadHundler(void *arg) {
    th_Args *th_args = (th_Args *)arg;
    int thread_n = th_args->thread_n;

    for(int i = 1; i < 6; i++) {

        struct timespec start_time, current_time;
        clock_gettime(CLOCK_REALTIME, &start_time);
        
        volatile unsigned long long j;
        for (j=0; j < 32000000ULL; j++)

        clock_gettime(CLOCK_REALTIME, &current_time);

        double epoch = start_time.tv_sec + start_time.tv_nsec / 1e9; 
        double elapse_time = (current_time.tv_sec + (current_time.tv_nsec / 1e9)) - (start_time.tv_sec + (start_time.tv_nsec / 1e9));

        printf("[%0.9f] Thread %d - Iteracion %d: Coste=%f s", epoch, thread_n, i, elapse_time);

        if(elapse_time > 0.9) {
            printf(" (fallo temporal)\n");
            continue;
        }

        printf("\n");

        usleep((0.9 - elapse_time) * 1000000);
    }

    free(th_args);

    return NULL;
}

int main(int argc, char *argv[]){

    pthread_t thread_id[MAX_THR];
    th_Args *th_args[MAX_THR];

    for(int i = 0; i < MAX_THR; i++) {
        th_args[i] = (th_Args *)malloc(sizeof(th_Args));
        th_args[i]->thread_n = i + 1;
        if(pthread_create(&thread_id[i], NULL, ThreadHundler,(void *) th_args[i])) {
            fprintf(stderr, "Error creating thread");
            exit(1);
        }
    }

    for(int j = 0; j < MAX_THR; j++) {
        if(pthread_join(thread_id[j], NULL) != 0) {
            fprintf(stderr, "Error joining thread");
            exit(1);
        }
    }
}