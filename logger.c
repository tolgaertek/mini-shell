#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "logger.h"

#define QUEUE_SIZE 20
#define MSG_LEN 256

char log_queue[QUEUE_SIZE][MSG_LEN];
int q_front = 0;
int q_rear = 0;
int q_count = 0;
int keep_running = 1;

pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t log_cond = PTHREAD_COND_INITIALIZER;
pthread_t logger_thread;

void* logger_task(void *arg) {
    (void)arg;
    FILE *fp = fopen("shell.log", "a");
    if (!fp) { perror("Log dosyasi acilamadi"); return NULL; }

    while (1) {
        pthread_mutex_lock(&log_mutex);

        while (q_count == 0 && keep_running) {
            pthread_cond_wait(&log_cond, &log_mutex);
        }

        if (q_count == 0 && !keep_running) {
            pthread_mutex_unlock(&log_mutex);
            break;
        }

        fprintf(fp, "%s\n", log_queue[q_front]);
        fflush(fp); 
        
        q_front = (q_front + 1) % QUEUE_SIZE;
        q_count--;

        pthread_mutex_unlock(&log_mutex);
    }
    fclose(fp);
    return NULL;
}

void init_logger() {
    pthread_create(&logger_thread, NULL, logger_task, NULL);
}

void add_log(const char *message) {
    pthread_mutex_lock(&log_mutex);
    
    if (q_count < QUEUE_SIZE) {
        strncpy(log_queue[q_rear], message, MSG_LEN - 1);
        log_queue[q_rear][MSG_LEN - 1] = '\0';
        q_rear = (q_rear + 1) % QUEUE_SIZE;
        q_count++;
        pthread_cond_signal(&log_cond);
    }
    
    pthread_mutex_unlock(&log_mutex);
}

void stop_logger() {
    pthread_mutex_lock(&log_mutex);
    keep_running = 0;
    pthread_cond_broadcast(&log_cond); 
    pthread_mutex_unlock(&log_mutex);
    
    pthread_join(logger_thread, NULL);
}

