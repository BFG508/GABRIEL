// The few things that differ between a computer and a phone.
#ifndef PLATFORM_H
#define PLATFORM_H

#include "raylib.h"

void StartPlatform(void);            // After the window exists.
void StopPlatform(void);
bool IsPhone(void);
bool HasTiltSensor(void);
void CalibrateTilt(void);           // Takes the current position of the phone as neutral.
Vector2 GetTilt(void);              // -1..1. x: to the right, y: toward the player.
bool WasAppSuspended(void);         // True once after coming back from the background.
void VibratePhone(int milliseconds);
float GetRefreshPeriod(void);       // Seconds between two images of the screen, or 0.
int GetFastestRate(void);           // The most images per second that the screen offers, or 0.
void AskForScreenRate(int perSecond);   // On a phone that can change it. 0 asks for the fastest one.
void SetScreenSync(bool on);        // Whether showing an image waits for the screen.
void SetWindowShape(bool windowed, int lines);      // A window with these lines, or 0 for two thirds of the screen. Nothing on a phone.
void CheckGamepads(void);           // Notices a gamepad that comes or goes. raylib does it on a computer.
// Asks the next reading of the controls to wait until the screen starts a new image.
void ExpectScreen(bool expect);
// Between two pieces of the first loading. Android closes a game that does not
// answer for five seconds, for example when the player leaves meanwhile.
void AnswerSystem(void);
// Tells the player why the game cannot start.
void ShowProblem(const char *text);
const char *GetSaveFolder(void);     // Private to the player. Made if it is missing.

#endif
