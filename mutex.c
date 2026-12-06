#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>

#define READERS_COUNT 10
#define WRITES_COUNT 20

char shared_array[64] = "0";
int finished = 0;
pthread_mutex_t mutex;

void pause_thread(long milliseconds){
    struct timespec delay;

    delay.tv_sec = milliseconds / 1000;
    delay.tv_nsec = (milliseconds % 1000) * 1000000L;

    nanosleep(&delay, NULL);

}

void* reader(void* arg){

    (void)arg;

    long tid = (long)syscall(SYS_gettid);

    while(1){

        pthread_mutex_lock(&mutex);

        printf("Читающий поток TID=%ld | Массив: %s\n",
                tid, shared_array);

        int done = finished;

        pthread_mutex_unlock(&mutex);

        if (done)
            break;

        pause_thread(100);
    }

    return NULL;

}

void* writer(void* arg){

    (void)arg;

    for(int i = 1; i <= WRITES_COUNT; i++){

        pthread_mutex_lock(&mutex);

        snprintf(shared_array, sizeof(shared_array), "%d", i);

        printf("Пишуший поток | Записано: %s\n", shared_array);

        pthread_mutex_unlock(&mutex);

        pause_thread(300);

    }

    pthread_mutex_lock(&mutex);
    finished = 1;
    pthread_mutex_unlock(&mutex);

    return NULL;

}

int main(void){

    pthread_t readers[READERS_COUNT];
    pthread_t writer_thread;

    int created = 0;
    
    if (pthread_mutex_init(&mutex, NULL) != 0){

        fprintf(stderr, "Ошибка инициализации мьютекса\n");
        return 1;

    }

    for (int i = 0; i < READERS_COUNT; i++){

        int error = pthread_create(&readers[i], NULL, reader, NULL);

        if (error != 0){

            fprintf(stderr, "Ошибка создания читающего потока: %s\n", strerror(error));
            break;

        }

        created++;

    }

    if (created == READERS_COUNT){

        int error = pthread_create(&writer_thread, NULL, writer, NULL);

        if (error != 0){

            fprintf(stderr, "Ошибка создания пишущего потока: %s\n", strerror(error));

            pthread_mutex_lock(&mutex);
            finished = 1;
            pthread_mutex_unlock(&mutex);

        }

        else{

            pthread_join(writer_thread, NULL);

        }
    }

    else{

        pthread_mutex_lock(&mutex);
        finished = 1;
        pthread_mutex_unlock(&mutex);

    }

    for (int i = 0; i < created; i++){

        pthread_join(readers[i], NULL);

    }

    pthread_mutex_destroy(&mutex);

    printf("\nВсе потоки завершили работу.\n");

    return 0;

}