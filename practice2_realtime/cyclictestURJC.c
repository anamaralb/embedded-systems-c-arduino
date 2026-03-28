#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <pthread.h>
#include <fcntl.h>
#include <time.h>
#include <sched.h>

#define SLEEP_TIME 1000 

struct thread_data{
    double avg_latency;
    double max_latency;
    double *latencies;
    int cpu;
    int iteration;
};

void *ThreadHundler(void *arg) {

    int *cpu = (int *) arg;
    struct thread_data *th_data = malloc(sizeof(struct thread_data));
    th_data->cpu = *cpu;
    th_data->iteration = 0;
    th_data->avg_latency = 0;
    th_data->max_latency = 0;
    th_data->latencies = malloc(60000 * sizeof(double));

    double total_latency = 0;
    struct sched_param param;
    param.sched_priority=99;

    if(pthread_setschedparam (pthread_self(), SCHED_FIFO, &param) != 0) {
        fprintf(stderr, "Error: pthread_setschedparam\n");
    }

    cpu_set_t cpuset;
    pthread_t thread;
    thread = pthread_self();

    CPU_ZERO(&cpuset);
    CPU_SET(*cpu, &cpuset);

    if(pthread_setaffinity_np(thread, sizeof(cpuset), &cpuset) != 0) {
        fprintf(stderr, "Error: pthread_setschedparam\n");
    }

    struct timespec Start_time, Current_time, Total_time;
    clock_gettime(CLOCK_MONOTONIC, &Total_time);

    while((Current_time.tv_sec - Total_time.tv_sec) < 60) {
        clock_gettime(CLOCK_MONOTONIC, &Start_time);
        usleep(SLEEP_TIME);
        clock_gettime(CLOCK_MONOTONIC, &Current_time);

        double latency = ((Current_time.tv_sec + (Current_time.tv_nsec)/1e9) - 
                       (Start_time.tv_sec + (Start_time.tv_nsec)/1e9) - SLEEP_TIME/1e6)*1e9;

        total_latency += latency;
        if (latency > th_data->max_latency) {
            th_data->max_latency = latency;
        }

        th_data->iteration++;
        th_data->latencies[th_data->iteration] = latency;
    }

    th_data->avg_latency = total_latency / th_data->iteration;
    pthread_exit(th_data);
}

int main(int argc, char *argv[]) {
    if (argc > 1) {
        fprintf(stderr, "Uso: %s\n", argv[0]);
        exit(1);
    }

    int N= (int) sysconf(_SC_NPROCESSORS_ONLN);

    static int32_t latency_target_value = 0;
    int latency_target_fd = open("/dev/cpu_dma_latency", O_RDWR);
    write(latency_target_fd, &latency_target_value, 4);

    pthread_t thread_id[N];

    for(int i = 0; i < N; i++) {
        int *cpu_num = (int*)malloc(sizeof(int));
        *cpu_num = i;
        if(pthread_create(&thread_id[i], NULL, ThreadHundler,(void *) cpu_num)) {
            fprintf(stderr, "Error creating thread\n");
            exit(1);
        }
    }

    FILE *csv_file = fopen("cyclictestURJC.csv", "w");
    if (csv_file == NULL) {
        fprintf(stderr, "Error creating csv file\n");
        exit(1);
    }

    double avg_latency = 0;
    double max_latency = 0;

    struct thread_data *latencies_data[N];

    for(int j = 0; j < N; j++) {
        if(pthread_join(thread_id[j], (void **)&latencies_data[j]) != 0) {
            fprintf(stderr, "Error joining thread\n");
            exit(1);
        }

        printf("[%d] latencia media = %f ns. | max = %f ns\n", j, latencies_data[j]->avg_latency, latencies_data[j]->max_latency);

        for (int i = 0; i < 60000; ++i) { 
            fprintf(csv_file, "%d, %d, %f\n", j, latencies_data[j]->iteration, latencies_data[j]->latencies[i]);
        }

        avg_latency += latencies_data[j]->avg_latency;
        if (latencies_data[j]->max_latency > max_latency) {
            max_latency = latencies_data[j]->max_latency;
        }

        free(latencies_data[j]->latencies);
        free(latencies_data[j]);
    }

    close(latency_target_fd);

    printf("Total latencia media = %f ns. | max = %f ns\n", avg_latency / N, max_latency);

    fclose(csv_file);
}