// One job that runs beside the game, so that the screen never freezes.
#ifndef WORKER_H
#define WORKER_H

#include <stdbool.h>

void StartWork(void (*job)(void));      // The job must not draw or play sounds.
bool IsWorkDone(void);
void FinishWork(void);                  // Waits for the job if it has not ended.

#endif
