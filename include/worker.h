// One job that runs beside the game, so that the screen never freezes.
#ifndef WORKER_H
#define WORKER_H

#include <stdbool.h>

void StartWork(void (*job)(void));      // The job must not draw or play sounds.
bool IsWorkDone(void);
void FinishWork(void);                  // Waits for the job if it has not ended.
// A web page has only one thread, so there the job works a little in each image.
void HelpWork(float seconds);           // More of it at once, while nothing else matters.
void ShareTurn(void);                   // Inside a job, between two short pieces: the game may go on here.

#endif
