#include "worker.h"

#include <pthread.h>
#include <stddef.h>

static pthread_t thread;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static bool running, done = true;
static void (*currentJob)(void);

static void SetDone(bool value) {
    pthread_mutex_lock(&lock);
    done = value;
    pthread_mutex_unlock(&lock);
}

static void *RunJob(void *unused) {
    currentJob();
    SetDone(true);
    return unused;
}

void StartWork(void (*job)(void)) {
    FinishWork();
    currentJob = job;
    SetDone(false);
    running = pthread_create(&thread, NULL, RunJob, NULL) == 0;
    if (!running) RunJob(NULL);     // Slower, but it works.
}

bool IsWorkDone(void) {
    pthread_mutex_lock(&lock);
    bool value = done;
    pthread_mutex_unlock(&lock);
    return value;
}

void FinishWork(void) {
    if (running) pthread_join(thread, NULL);
    running = false;
}
