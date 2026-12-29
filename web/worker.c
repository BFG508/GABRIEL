// The jobs of include/worker.h inside a web page. A page can only have a second
// thread if its server sends special headers. GitHub Pages does not send them,
// and a file on the computer has no server. Here a job has its own stack, works
// for a few milliseconds in each image and then gives the turn back to the game.
#include "worker.h"

#include <emscripten.h>
#include <emscripten/fiber.h>
#include <stddef.h>

#define JOB_STACK (1 << 20)
#define SAVED_STACK (1 << 16)       // For the functions that are waiting for their turn.
#define USUAL_TURN 0.003f           // Seconds of each image.

static char jobStack[JOB_STACK] __attribute__((aligned(16)));
static char savedJob[SAVED_STACK] __attribute__((aligned(16))), savedGame[SAVED_STACK] __attribute__((aligned(16)));
static emscripten_fiber_t game, worker;
static void (*currentJob)(void);
static bool done = true, inside;
static double turnEnds;

// Emscripten must know that it can stop here: web/build.sh names this function.
static void RunJob(void *unused) {
    (void)unused;
    currentJob();
    done = true;
    inside = false;
    emscripten_fiber_swap(&worker, &game);
}

void StartWork(void (*job)(void)) {
    static bool prepared;
    FinishWork();
    if (!prepared) emscripten_fiber_init_from_current_context(&game, savedGame, sizeof(savedGame));
    prepared = true;
    emscripten_fiber_init(&worker, RunJob, NULL, jobStack, sizeof(jobStack), savedJob, sizeof(savedJob));
    currentJob = job;
    done = false;
}

void HelpWork(float seconds) {
    if (done || inside) return;
    turnEnds = emscripten_get_now() + (double)seconds * 1000.0;
    inside = true;
    emscripten_fiber_swap(&game, &worker);
}

void ShareTurn(void) {
    if (!inside || emscripten_get_now() < turnEnds) return;
    inside = false;
    emscripten_fiber_swap(&worker, &game);
}

bool IsWorkDone(void) {
    HelpWork(USUAL_TURN);
    return done;
}

void FinishWork(void) {
    while (!done) HelpWork(1.0f);
}
