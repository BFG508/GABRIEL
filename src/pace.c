#include "pace.h"

#include <math.h>

#include "core.h"
#include "platform.h"
#include "target.h"

#define SMALLEST_MARGIN 0.0025f
#define SLOWEST_EVEN 0.0205f        // Below 50 images per second, speed matters more than evenness.

static Pace pace = { .period = 1.0f / 60.0f, .margin = 0.004f, .images = 1 };
static double started, shown, due;  // `due`: when the next frame may start, without the screen.
static int limit;                   // Images per second, or 0.
static bool loose, checked;         // Without waiting for the screen.
static float waited;
static float lateShare = -1.0f;      // Of the last images in a browser. Negative: not measured yet.
static int frames;

// --- Decisions -------------------------------------------------------------

void LearnPace(Pace *p, float work, float interval) {
    float wanted = p->period * (float)p->images;
    // Rises at once and falls slowly, because one late image is worse than a little more delay.
    p->work = Lerp(p->work, work, work > p->work ? 0.5f : 0.04f);
    bool isLate = interval > wanted + p->period * 0.5f;
    p->late = isLate ? p->late + 1 : 0;
    p->onTime = isLate || interval < wanted * 0.5f ? 0 : p->onTime + 1;
    if (isLate) p->margin = fminf(p->margin + 0.0015f, wanted * 0.6f);
    else p->margin = fmaxf(p->margin - 0.000008f, SMALLEST_MARGIN);
    if (!p->parallel && p->late >= 20) {
        // On a fast screen, an even half speed looks better than an uneven full one.
        if (wanted + p->period < SLOWEST_EVEN) p->images++;
        else p->parallel = true;
        p->onTime = p->late = 0;
    } else if (p->onTime >= 120) {
        p->parallel = false;
        if (p->images > (p->least > 1 ? p->least : 1) && p->work < (wanted - p->period) * 0.7f) p->images--;
        p->onTime = 10;
    }
}

float GetPaceDelay(const Pace *p) {
    // The player asked for fewer images: always let the others of the screen go by.
    float least = p->least > 1 ? p->period * ((float)p->least - 0.8f) : 0.0f;
    if (p->parallel || p->onTime < 10) return least;    // Without a steady screen there is nothing to aim at.
    return fmaxf(p->period * (float)p->images - p->work - p->margin, 0.0f);
}

// The screen shows its images at even intervals, whatever the clock of the
// processor says. Motion is smooth only if the game counts the same way.
float GetSteadyTime(float elapsed, float period) {
    float images = roundf(elapsed / period);
    return images >= 1.0f && images <= 4.0f && fabsf(elapsed - images * period) < period * 0.35f ? images * period : elapsed;
}

int GetEvenImages(float period, int perSecond) {
    if (perSecond <= 0) return 1;
    float images = 1.0f / (period * (float)perSecond), whole = roundf(images);
    return whole >= 1.0f && fabsf(images - whole) < 0.03f * whole ? (int)whole : 0;
}

float LearnLate(float late, float interval, float goal) {
    if (interval > 0.25f) return late;          // The page was hidden, or something was loading.
    return Lerp(late, interval > goal * 1.3f ? 1.0f : 0.0f, 0.04f);
}

// With every image on time there is room for more, and with one late in eight there is too much work.
float GetLateWork(float late, float goal) { return goal * 0.80f * (0.35f + 5.2f * late); }

// --- The clock -------------------------------------------------------------

static void FitLimit(void) {
    int images = GetEvenImages(pace.period, limit);
    if (checked && pace.least == images && loose == (images == 0)) return;
    checked = true;
    loose = images == 0 && !IsWebPage();
    pace.least = images;
    pace.images = images > 1 ? images : 1;
    pace.parallel = false;
    pace.onTime = pace.late = 0;
    due = 0.0;
    SetScreenSync(!loose);
}

void SetFrameLimit(int perSecond) {
    if (limit == perSecond && checked) return;
    limit = perSecond;
    AskForScreenRate(limit);
    FitLimit();
}

// Sleeping is only exact to a millisecond or two, so the last part is spent looking at the clock.
static void WaitUntil(double moment) {
    double left = moment - GetTime();
    if (left > 0.0025) WaitTime(left - 0.002);
    while (GetTime() < moment) {}
}

// Going below 60 images per second only to reach a faster screen is not worth it.
static float GetGoal(void) { return fmaxf(GetWantedPeriod(), 1.0f / 60.0f); }

float BeginFrame(void) {
    if (frames++ % 120 == 0) {
        float period = GetRefreshPeriod();
        if (period > 0.0f) pace.period = period;
        FitLimit();
    }
    CheckGamepads();
    // A browser starts each image when it wants to. With fewer images per second, the others go by.
    if (WaitForScreen()) {
        while (due > GetTime() + (double)pace.period * 0.5) WaitForScreen();
        double now = GetTime(), length = limit > 0 ? 1.0 / (double)limit : 0.0;
        due = due > now - length ? due + length : now + length;
        PollInputEvents();
        float passed = (float)(now - started);
        started = now;
        lateShare = LearnLate(fmaxf(lateShare, 0.0f), passed, GetGoal());
        return GetSteadyTime(passed, pace.period);
    }
    if (loose) {
        if (IsWindowCovered()) WaitTime(0.05);
        double before = GetTime(), length = 1.0 / (double)limit;
        if (due > before && due < before + 0.05) WaitUntil(due);
        double now = GetTime();
        waited = (float)(now - before);
        due = due > now - length ? due + length : now + length;
        PollInputEvents();
        float passed = (float)(now - started);
        started = now;
        return passed;
    }
    if (!IsPhone()) {
        if (IsWindowCovered()) WaitTime(0.05);
        double wait = shown + (double)GetPaceDelay(&pace) - GetTime();
        if (wait > 0.0005 && wait < 0.05) WaitTime(wait);
    }
    ExpectScreen(!pace.parallel);
    PollInputEvents();
    double now = GetTime();
    float elapsed = (float)(now - started);
    started = now;
    return GetSteadyTime(elapsed, pace.period);
}

void EndFrame(void) {
    if (loose) {
        SwapScreenBuffer();
        double end = GetTime();
        float busy = (float)(end - shown) - waited;
        pace.work = Lerp(pace.work, busy, busy > pace.work ? 0.5f : 0.04f);
        shown = end;
        return;
    }
    // Waiting for the graphics card keeps finished images from piling up in a queue.
    if (!pace.parallel) WaitForGraphics();
    float work = (float)(GetTime() - started);
    SwapScreenBuffer();
    if (!pace.parallel && !IsPhone() && !IsWebPage()) WaitForGraphics();
    double now = GetTime();
    float interval = (float)(now - shown);
    LearnPace(&pace, pace.parallel ? interval : work, interval);
    shown = now;
}

void ForgetPace(void) {
    pace.onTime = pace.late = 0;
    started = shown = GetTime();
}

void ForgetFrameWork(void) { pace.work = 0.0f; lateShare = -1.0f; }
float GetFrameWork(void) { return !IsWebPage() ? pace.work : lateShare < 0.0f ? 0.0f : GetLateWork(lateShare, GetGoal()); }
float GetScreenPeriod(void) { return pace.period; }
float GetWantedPeriod(void) { return limit > 0 ? 1.0f / (float)limit : pace.period; }
