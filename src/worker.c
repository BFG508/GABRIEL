#include "worker.h"

// A web page has its own version of this file in web/worker.c.
#if !defined(PLATFORM_WEB)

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
    pthread_attr_t options;
    pthread_attr_init(&options);
    pthread_attr_setstacksize(&options, 4U << 20);      // macOS would give it only half a megabyte.
    running = pthread_create(&thread, &options, RunJob, NULL) == 0;
    pthread_attr_destroy(&options);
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

void HelpWork(float seconds) { (void)seconds; }
void ShareTurn(void) {}

#else
typedef int WorkerIsWeb;            // ISO C does not allow empty files.
#endif
