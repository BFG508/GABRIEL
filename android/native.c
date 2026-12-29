// Everything that only a phone needs: touch events, tilt, vibration, notches,
// full screen and pausing. There is no Java or Kotlin code in the game: Android
// starts it through NativeActivity, and the few functions that only exist in
// Java are called from here.
//
// This file replaces raylib's rcore.c in the build and includes it unchanged.
// That gives access to the size of the window and to the gamepad, which raylib
// 5.5 does not keep up to date on Android.
#include <android/keycodes.h>
#include <android/log.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/sensor.h>
#include <dlfcn.h>
#include <jni.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int PollLooper(int timeout, int *fd, int *events, void **data);
static int32_t NextInputEvent(AInputQueue *queue, AInputEvent **event);

#define ANativeActivity_onCreate StartGlue
#define AInputQueue_getEvent NextInputEvent
#include "android_native_app_glue.c"
#undef ANativeActivity_onCreate
#undef AInputQueue_getEvent
#define ALooper_pollOnce PollLooper
#include "rcore.c"
#undef ALooper_pollOnce
#undef fopen

#include "audio.h"
#include "canvas.h"
#include "core.h"
#include "platform.h"

#define GRAVITY_ON_EARTH 9.81f
#define TILT_ROLL_RANGE 0.50f       // Radians for the full deflection.
#define TILT_PITCH_RANGE 0.38f
#define LONGEST_WAIT 40             // Milliseconds to wait for the screen before drawing anyway.
#define ASLEEP_WAIT 200             // Milliseconds between two looks at a window without focus.

// --- Shared by the interface thread of Android and the game thread ----------

static volatile int safeSide, safeTop, safeBottom;      // Pixels hidden by notches and corners.

// --- Game thread -----------------------------------------------------------

static bool answering;             // Only the notices of the system matter: do not wait for anything else.
static bool holdInput;              // One press or release per frame: quick taps are never lost.
static bool suspended;
static JNIEnv *gameEnv;
static void (*handleCommand)(struct android_app *app, int32_t command);
static int32_t (*handleInput)(struct android_app *app, AInputEvent *event);

static ASensorManager *sensors;
static ASensorEventQueue *sensorQueue;
static const ASensor *accelerometer;
static Vector3 gravity;             // Filtered, in the axes of the device.
static int displayRotation;         // Quarter turns.
static float neutralPitch;
static int wantedRate = -1;         // Images per second asked for, or -1 before anybody asks.

static int32_t NextInputEvent(AInputQueue *queue, AInputEvent **event) {
    if (holdInput) return -1;       // The rest waits in the queue until the next frame.
    int32_t result = AInputQueue_getEvent(queue, event);
    if (result >= 0) {
        int32_t type = AInputEvent_getType(*event);
        if (type == AINPUT_EVENT_TYPE_KEY) holdInput = true;
        if (type == AINPUT_EVENT_TYPE_MOTION) {
            int32_t action = AMotionEvent_getAction(*event) & AMOTION_EVENT_ACTION_MASK;
            holdInput = action == AMOTION_EVENT_ACTION_DOWN || action == AMOTION_EVENT_ACTION_UP;
        }
    }
    return result;
}

// raylib reads the size of the window only once. This keeps it right after
// turning or unfolding a phone, splitting the screen or hiding the system bars.
static void UpdateWindowSize(void) {
    ANativeWindow *window = platform.app->window;
    if (window == NULL) return;
    int width = ANativeWindow_getWidth(window), height = ANativeWindow_getHeight(window);
    if (width <= 0 || height <= 0 || (width == (int)CORE.Window.display.width && height == (int)CORE.Window.display.height)) return;
    CORE.Window.display.width = CORE.Window.screen.width = CORE.Window.currentFbo.width = (unsigned int)width;
    CORE.Window.display.height = CORE.Window.screen.height = CORE.Window.currentFbo.height = (unsigned int)height;
    CORE.Window.renderOffset = (Point){ 0, 0 };
    SetupViewport(width, height);
}

static void UseNativeSize(ANativeWindow *window) {
    if (window != NULL) ANativeWindow_setBuffersGeometry(window, 0, 0, 0);
}

// --- Rhythm of the screen ---
// The Choreographer of Android tells when the screen starts a new image. It
// exists since Android 7, so it is looked for when the game starts.

typedef void (*FrameCallback)(long time, void *data);
static void *choreographer;
static void (*postFrameCallback)(void *choreographer, FrameCallback callback, void *data);
static bool waitsForScreen;
static double waitStarted;

static void OnScreenStart(long time, void *data) {
    (void)time;
    (void)data;
    waitsForScreen = false;
}

static void FindChoreographer(void) {
    void *library = dlopen("libandroid.so", RTLD_NOW);
    if (library == NULL) return;
    void *(*getInstance)(void) = NULL;
    *(void **)&getInstance = dlsym(library, "AChoreographer_getInstance");
    *(void **)&postFrameCallback = dlsym(library, "AChoreographer_postFrameCallback");
    choreographer = getInstance != NULL && postFrameCallback != NULL ? getInstance() : NULL;
}

void ExpectScreen(bool expect) {
    if (choreographer == NULL || !expect || waitsForScreen) return;
    waitsForScreen = true;
    waitStarted = GetTime();
    postFrameCallback(choreographer, OnScreenStart, NULL);
}

static void WakeUpIfFocused(void);

static int PollLooper(int timeout, int *fd, int *events, void **data) {
    const struct android_app *app = platform.app;
    // Only a running game waits for the next frame. Anywhere else a touch that nobody takes keeps raylib reading forever.
    if (answering || app->destroyRequested != 0 || app->window == NULL || !CORE.Window.ready || !platform.appEnabled) holdInput = false;
    if (app->destroyRequested != 0) {
        if (!CORE.Window.ready) _exit(0);    // Closed before the window ever existed.
        timeout = 0;                        // raylib would wait here forever.
    } else if (!CORE.Window.ready) {
        timeout = 10;
    } else if (app->window == NULL) {
        timeout = -1;                       // Nothing to draw on: wait for the new window.
    } else if (answering) {
        timeout = 0;
    } else if (!platform.appEnabled) {
        timeout = ASLEEP_WAIT;              // Still visible behind something else.
    } else if (holdInput) {
        holdInput = false;
        if (data != NULL) *data = NULL;
        return ALOOPER_POLL_TIMEOUT;
    } else if (waitsForScreen) {            // Touches keep arriving meanwhile, so the last one is always fresh.
        int left = LONGEST_WAIT - (int)((GetTime() - waitStarted) * 1000.0);
        timeout = left > 0 ? left : 0;
    }
    int result = ALooper_pollOnce(timeout, fd, events, data);
    if (result == ALOOPER_POLL_TIMEOUT) waitsForScreen = false;
    if (result == ALOOPER_POLL_TIMEOUT && CORE.Window.ready && !platform.appEnabled) WakeUpIfFocused();
    if (result == ALOOPER_POLL_TIMEOUT && CORE.Window.ready) {
        UpdateWindowSize();
        SetCanvasInsets((float)safeSide, (float)safeTop, (float)safeSide, (float)safeBottom);
    }
    return result;
}

static void EnableTilt(bool enable) {
    if (sensorQueue == NULL || accelerometer == NULL) return;
    if (enable) {
        ASensorEventQueue_enableSensor(sensorQueue, accelerometer);
        ASensorEventQueue_setEventRate(sensorQueue, accelerometer, 20000);
    } else {
        ASensorEventQueue_disableSensor(sensorQueue, accelerometer);
    }
}

static void HandleCommand(struct android_app *app, int32_t command) {
    handleCommand(app, command);
    switch (command) {
        case APP_CMD_INIT_WINDOW:
            UseNativeSize(app->window);
            if (wantedRate >= 0) AskForScreenRate(wantedRate);      // It belonged to the window that is gone.
            break;
        case APP_CMD_GAINED_FOCUS:
            SetAudioPaused(false);
            EnableTilt(true);
            break;
        case APP_CMD_LOST_FOCUS:
            suspended = true;
            CORE.Input.Touch.pointCount = 0;
            CORE.Input.Touch.currentTouchState[0] = 0;
            SetAudioPaused(true);
            EnableTilt(false);
            break;
        // The sound device is released in the background, to save battery.
        case APP_CMD_START: InitAudio(); break;
        case APP_CMD_STOP: ShutdownAudio(); break;
        default: break;
    }
}

static int32_t HandleInput(struct android_app *app, AInputEvent *event) {
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        // A mouse or a pen that only hovers must not count as a finger.
        int32_t action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
        if (action >= AMOTION_EVENT_ACTION_HOVER_MOVE && action <= AMOTION_EVENT_ACTION_HOVER_EXIT) return 0;
    }
    int32_t result = handleInput(app, event);
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION && (AInputEvent_getSource(event) & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK) {
        // Some gamepads use other names for the same triggers.
        float left = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_LTRIGGER, 0) * 2.0f - 1.0f, right = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_RTRIGGER, 0) * 2.0f - 1.0f;
        float *axes = CORE.Input.Gamepad.axisState[0];
        axes[GAMEPAD_AXIS_LEFT_TRIGGER] = fmaxf(axes[GAMEPAD_AXIS_LEFT_TRIGGER], left);
        axes[GAMEPAD_AXIS_RIGHT_TRIGGER] = fmaxf(axes[GAMEPAD_AXIS_RIGHT_TRIGGER], right);
    }
    return result;
}

// --- Java functions --------------------------------------------------------

static bool Failed(JNIEnv *env) {
    if (!(*env)->ExceptionCheck(env)) return false;
    (*env)->ExceptionClear(env);
    return true;
}

static jmethodID FindMethod(JNIEnv *env, jobject object, const char *name, const char *signature) {
    jclass type = (*env)->GetObjectClass(env, object);
    jmethodID method = (*env)->GetMethodID(env, type, name, signature);
    (*env)->DeleteLocalRef(env, type);
    return Failed(env) ? NULL : method;
}

static jobject CallForObject(JNIEnv *env, jobject object, const char *name, const char *signature, ...) {
    if (object == NULL) return NULL;
    jmethodID method = FindMethod(env, object, name, signature);
    if (method == NULL) return NULL;
    va_list arguments;
    va_start(arguments, signature);
    jobject result = (*env)->CallObjectMethodV(env, object, method, arguments);
    va_end(arguments);
    return Failed(env) ? NULL : result;
}

static int CallForInt(JNIEnv *env, jobject object, const char *name) {
    if (object == NULL) return 0;
    jmethodID method = FindMethod(env, object, name, "()I");
    if (method == NULL) return 0;
    int result = (*env)->CallIntMethod(env, object, method);
    return Failed(env) ? 0 : result;
}

// The notice of the focus can get lost while the phone turns around at the start.
static void WakeUpIfFocused(void) {
    if (gameEnv == NULL || platform.app->activityState != APP_CMD_RESUME) return;
    jobject activity = platform.app->activity->clazz;
    jmethodID method = FindMethod(gameEnv, activity, "hasWindowFocus", "()Z");
    if (method == NULL) return;
    bool focused = (*gameEnv)->CallBooleanMethod(gameEnv, activity, method);
    if (!Failed(gameEnv) && focused) HandleCommand(platform.app, APP_CMD_GAINED_FOCUS);
}

static int ReadRotation(void) {
    if (gameEnv == NULL || (*gameEnv)->PushLocalFrame(gameEnv, 16) != 0) return displayRotation;
    jobject manager = CallForObject(gameEnv, platform.app->activity->clazz, "getWindowManager", "()Landroid/view/WindowManager;");
    jobject display = CallForObject(gameEnv, manager, "getDefaultDisplay", "()Landroid/view/Display;");
    int rotation = display != NULL ? CallForInt(gameEnv, display, "getRotation") : displayRotation;
    (*gameEnv)->PopLocalFrame(gameEnv, NULL);
    return rotation & 3;
}

// --- platform.h ------------------------------------------------------------

// If the player has left, the loading waits here until the window comes back.
void AnswerSystem(void) {
    answering = true;
    PollInputEvents();
    answering = false;
}

float GetRefreshPeriod(void) {
    if (gameEnv == NULL || (*gameEnv)->PushLocalFrame(gameEnv, 16) != 0) return 0.0f;
    jobject manager = CallForObject(gameEnv, platform.app->activity->clazz, "getWindowManager", "()Landroid/view/WindowManager;");
    jobject display = CallForObject(gameEnv, manager, "getDefaultDisplay", "()Landroid/view/Display;");
    jmethodID method = display != NULL ? FindMethod(gameEnv, display, "getRefreshRate", "()F") : NULL;
    float rate = method != NULL ? (*gameEnv)->CallFloatMethod(gameEnv, display, method) : 0.0f;
    if (Failed(gameEnv)) rate = 0.0f;
    (*gameEnv)->PopLocalFrame(gameEnv, NULL);
    return rate >= 30.0f ? 1.0f / rate : 0.0f;
}

int GetFastestRate(void) {
    if (gameEnv == NULL || (*gameEnv)->PushLocalFrame(gameEnv, 16) != 0) return 0;
    jobject manager = CallForObject(gameEnv, platform.app->activity->clazz, "getWindowManager", "()Landroid/view/WindowManager;");
    jobject display = CallForObject(gameEnv, manager, "getDefaultDisplay", "()Landroid/view/Display;");
    jfloatArray rates = (jfloatArray)CallForObject(gameEnv, display, "getSupportedRefreshRates", "()[F");
    float best = 0.0f;
    for (jsize i = 0; rates != NULL && i < (*gameEnv)->GetArrayLength(gameEnv, rates); i++) {
        float rate = 0.0f;
        (*gameEnv)->GetFloatArrayRegion(gameEnv, rates, i, 1, &rate);
        best = fmaxf(best, rate);
    }
    (*gameEnv)->PopLocalFrame(gameEnv, NULL);
    return (int)roundf(best);
}

// Android 11 lets a game ask for a faster screen. Many phones stay at 60 until somebody does.
void AskForScreenRate(int perSecond) {
    void *library = dlopen("libandroid.so", RTLD_NOW);
    int32_t (*setFrameRate)(ANativeWindow *window, float rate, int8_t compatibility) = NULL;
    if (library != NULL) *(void **)&setFrameRate = dlsym(library, "ANativeWindow_setFrameRate");
    wantedRate = perSecond;
    if (setFrameRate != NULL && platform.app->window != NULL) setFrameRate(platform.app->window, (float)(perSecond > 0 ? perSecond : GetFastestRate()), 0);
}

void SetScreenSync(bool on) { eglSwapInterval(platform.device, on ? 1 : 0); }
void SetWindowShape(bool windowed, int lines) { (void)windowed; (void)lines; }
float GetPixelsPerPoint(void) { return 1.0f; }
bool IsWindowCovered(void) { return false; }

// raylib only learns about a gamepad when somebody uses it, and never that it is gone.
void CheckGamepads(void) {
    static double next;
    double now = GetTime();
    if (now < next && next < now + 2.0) return;
    next = now + 1.0;
    if (gameEnv == NULL || (*gameEnv)->PushLocalFrame(gameEnv, 32) != 0) return;
    const jint joystick = 0x01000010;           // InputDevice.SOURCE_JOYSTICK: it has sticks, and not only buttons.
    bool found = false;
    jclass type = (*gameEnv)->FindClass(gameEnv, "android/view/InputDevice");
    jmethodID getIds = Failed(gameEnv) ? NULL : (*gameEnv)->GetStaticMethodID(gameEnv, type, "getDeviceIds", "()[I");
    jmethodID getDevice = Failed(gameEnv) || getIds == NULL ? NULL : (*gameEnv)->GetStaticMethodID(gameEnv, type, "getDevice", "(I)Landroid/view/InputDevice;");
    if (!Failed(gameEnv) && getDevice != NULL) {
        jintArray ids = (jintArray)(*gameEnv)->CallStaticObjectMethod(gameEnv, type, getIds);
        jsize count = Failed(gameEnv) || ids == NULL ? 0 : (*gameEnv)->GetArrayLength(gameEnv, ids);
        for (jsize i = 0; i < count && !found; i++) {
            jint id = 0;
            (*gameEnv)->GetIntArrayRegion(gameEnv, ids, i, 1, &id);
            jobject one = (*gameEnv)->CallStaticObjectMethod(gameEnv, type, getDevice, id);
            if (Failed(gameEnv) || one == NULL) continue;
            found = (CallForInt(gameEnv, one, "getSources") & joystick) == joystick;
            (*gameEnv)->DeleteLocalRef(gameEnv, one);
        }
        if (!found && CORE.Input.Gamepad.ready[0]) {    // Nobody holds its buttons any more.
            for (int b = 0; b < MAX_GAMEPAD_BUTTONS; b++) CORE.Input.Gamepad.currentButtonState[0][b] = 0;
            for (int a = GAMEPAD_AXIS_LEFT_X; a <= GAMEPAD_AXIS_RIGHT_Y; a++) CORE.Input.Gamepad.axisState[0][a] = 0.0f;
            CORE.Input.Gamepad.axisState[0][GAMEPAD_AXIS_LEFT_TRIGGER] = CORE.Input.Gamepad.axisState[0][GAMEPAD_AXIS_RIGHT_TRIGGER] = -1.0f;
        }
        CORE.Input.Gamepad.ready[0] = found;
    }
    (*gameEnv)->PopLocalFrame(gameEnv, NULL);
}

static int HandleSensor(int fd, int events, void *data) {
    (void)fd;
    (void)events;
    (void)data;
    static int count;
    ASensorEvent event;
    while (ASensorEventQueue_getEvents(sensorQueue, &event, 1) > 0) {
        if (event.type != ASENSOR_TYPE_ACCELEROMETER) continue;
        Vector3 now = { event.acceleration.x, event.acceleration.y, event.acceleration.z };
        gravity = Vector3Length(gravity) < 1.0f ? now : Vector3Lerp(gravity, now, 0.16f);
        // Turning the phone upside down swaps the axes, and Android gives no notice of it.
        if (++count % 50 == 0) displayRotation = ReadRotation();
    }
    return 1;
}

// Android 8 brought a new way to reach the sensors, and the old one still works on the phones before it.
static ASensorManager *FindSensors(void) {
    void *library = dlopen("libandroid.so", RTLD_NOW);
    if (library == NULL) return NULL;
    ASensorManager *(*getForPackage)(const char *package) = NULL, *(*getInstance)(void) = NULL;
    *(void **)&getForPackage = dlsym(library, "ASensorManager_getInstanceForPackage");
    if (getForPackage != NULL) return getForPackage("com.bfg508.gabriel");
    *(void **)&getInstance = dlsym(library, "ASensorManager_getInstance");
    return getInstance != NULL ? getInstance() : NULL;
}

void StartPlatform(void) {
    struct android_app *app = platform.app;
    handleCommand = app->onAppCmd;
    handleInput = app->onInputEvent;
    app->onAppCmd = HandleCommand;
    app->onInputEvent = HandleInput;
    CORE.Input.Gamepad.axisCount[0] = 6;
    CORE.Input.Gamepad.axisState[0][GAMEPAD_AXIS_LEFT_TRIGGER] = -1.0f;
    CORE.Input.Gamepad.axisState[0][GAMEPAD_AXIS_RIGHT_TRIGGER] = -1.0f;
    ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_KEEP_SCREEN_ON, 0);
    if ((*app->activity->vm)->AttachCurrentThread(app->activity->vm, &gameEnv, NULL) != JNI_OK) gameEnv = NULL;
    UseNativeSize(app->window);
    SetAudioPaused(!platform.appEnabled);

    sensors = FindSensors();
    accelerometer = sensors != NULL ? ASensorManager_getDefaultSensor(sensors, ASENSOR_TYPE_ACCELEROMETER) : NULL;
    if (accelerometer != NULL) sensorQueue = ASensorManager_createEventQueue(sensors, app->looper, ALOOPER_POLL_CALLBACK, HandleSensor, NULL);
    EnableTilt(true);
    displayRotation = ReadRotation();
    FindChoreographer();
}

void StopPlatform(void) {
    EnableTilt(false);
    platform.app->onAppCmd = handleCommand;
    platform.app->onInputEvent = handleInput;
    if (sensorQueue != NULL) {
        ASensorManager_destroyEventQueue(sensors, sensorQueue);
        sensorQueue = NULL;
    }
    suspended = holdInput = waitsForScreen = false;
    choreographer = NULL;
    if (gameEnv != NULL) (*platform.app->activity->vm)->DetachCurrentThread(platform.app->activity->vm);
    gameEnv = NULL;
}

bool IsPhone(void) { return true; }
bool IsWebPage(void) { return false; }
bool WaitForScreen(void) { return false; }
bool CanFillScreen(void) { return false; }
bool HasTiltSensor(void) { return accelerometer != NULL && sensorQueue != NULL; }

// The part of gravity along the right side and the top of the screen.
static Vector3 GetScreenGravity(void) {
    switch (displayRotation) {
        case 1: return (Vector3){ -gravity.y, gravity.x, gravity.z };
        case 2: return (Vector3){ -gravity.x, -gravity.y, gravity.z };
        case 3: return (Vector3){ gravity.y, -gravity.x, gravity.z };
        default: return gravity;
    }
}

static float GetPitchAngle(void) {
    Vector3 g = GetScreenGravity();
    return atan2f(g.y, g.z);
}

void CalibrateTilt(void) {
    displayRotation = ReadRotation();
    neutralPitch = GetPitchAngle();
}

Vector2 GetTilt(void) {
    if (!HasTiltSensor() || Vector3Length(gravity) < 1.0f) return (Vector2){ 0.0f, 0.0f };
    float roll = asinf(ClampF(-GetScreenGravity().x / GRAVITY_ON_EARTH, -1.0f, 1.0f));
    float pitch = WrapAngle(GetPitchAngle() - neutralPitch);
    return (Vector2){ ClampF(roll / TILT_ROLL_RANGE, -1.0f, 1.0f), ClampF(pitch / TILT_PITCH_RANGE, -1.0f, 1.0f) };
}

bool WasAppSuspended(void) {
    bool result = suspended;
    suspended = false;
    return result;
}

void VibratePhone(int milliseconds) {
    if (gameEnv == NULL || (*gameEnv)->PushLocalFrame(gameEnv, 16) != 0) return;
    jstring name = (*gameEnv)->NewStringUTF(gameEnv, "vibrator");
    jobject vibrator = CallForObject(gameEnv, platform.app->activity->clazz, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;", name);
    jmethodID vibrate = vibrator != NULL ? FindMethod(gameEnv, vibrator, "vibrate", "(J)V") : NULL;
    if (vibrate != NULL) {
        (*gameEnv)->CallVoidMethod(gameEnv, vibrator, vibrate, (jlong)milliseconds);
        Failed(gameEnv);
    }
    (*gameEnv)->PopLocalFrame(gameEnv, NULL);
}

void ShowProblem(const char *text) { TraceLog(LOG_ERROR, "GABRIEL: %s", text); }

const char *GetSaveFolder(void) { return platform.app->activity->internalDataPath; }
bool KeepSave(const char *path) { (void)path; return true; }

// --- Interface thread of Android --------------------------------------------

static void (*glueFocusChanged)(ANativeActivity *activity, int focused);
static void (*glueContentChanged)(ANativeActivity *activity, const ARect *area);
static void (*glueDestroy)(ANativeActivity *activity);

static jobject GetDecorView(ANativeActivity *activity) {
    jobject window = CallForObject(activity->env, activity->clazz, "getWindow", "()Landroid/view/Window;");
    return CallForObject(activity->env, window, "getDecorView", "()Landroid/view/View;");
}

static void HideSystemBars(ANativeActivity *activity) {
    JNIEnv *env = activity->env;
    if ((*env)->PushLocalFrame(env, 16) != 0) return;
    jobject view = GetDecorView(activity);
    jmethodID method = view != NULL ? FindMethod(env, view, "setSystemUiVisibility", "(I)V") : NULL;
    if (method != NULL) {
        // Stable layout behind both bars, both hidden, and they come back only for a moment.
        const jint flags = 0x0100 | 0x0200 | 0x0400 | 0x0002 | 0x0004 | 0x1000;
        (*env)->CallVoidMethod(env, view, method, flags);
        Failed(env);
    }
    (*env)->PopLocalFrame(env, NULL);
}

// The same margin on both sides, because the phone can be turned around.
static void ReadSafeArea(ANativeActivity *activity) {
    JNIEnv *env = activity->env;
    if (activity->sdkVersion < 28 || (*env)->PushLocalFrame(env, 24) != 0) return;
    int side = 0, top = 0, bottom = 0;
    jobject insets = CallForObject(env, GetDecorView(activity), "getRootWindowInsets", "()Landroid/view/WindowInsets;");
    jobject cutout = CallForObject(env, insets, "getDisplayCutout", "()Landroid/view/DisplayCutout;");
    if (cutout != NULL) {
        int left = CallForInt(env, cutout, "getSafeInsetLeft"), right = CallForInt(env, cutout, "getSafeInsetRight");
        side = left > right ? left : right;
        top = CallForInt(env, cutout, "getSafeInsetTop");
        bottom = CallForInt(env, cutout, "getSafeInsetBottom");
    }
    if (activity->sdkVersion >= 31 && insets != NULL) {
        jobject corner = CallForObject(env, insets, "getRoundedCorner", "(I)Landroid/view/RoundedCorner;", (jint)0);
        int radius = corner != NULL ? CallForInt(env, corner, "getRadius") * 3 / 10 : 0;
        if (radius > side) side = radius;
    }
    (*env)->PopLocalFrame(env, NULL);
    safeSide = side;
    safeTop = top;
    safeBottom = bottom;
}

static void OnFocusChanged(ANativeActivity *activity, int focused) {
    if (focused) {
        HideSystemBars(activity);
        ReadSafeArea(activity);
    }
    glueFocusChanged(activity, focused);
}

static void OnContentChanged(ANativeActivity *activity, const ARect *area) {
    ReadSafeArea(activity);
    glueContentChanged(activity, area);
}

// The glue waits here until the game has saved and closed. When Android only
// wants to create the activity again, for example after a change of system
// theme, the process goes on and main() starts once more.
static void OnDestroy(ANativeActivity *activity) {
    JNIEnv *env = activity->env;
    jmethodID method = FindMethod(env, activity->clazz, "isFinishing", "()Z");
    bool finishing = method != NULL && (*env)->CallBooleanMethod(env, activity->clazz, method);
    glueDestroy(activity);
    if (finishing) _exit(0);
}

JNIEXPORT void ANativeActivity_onCreate(ANativeActivity *activity, void *savedState, size_t savedStateSize);

// raylib 5.5 gives a warning with any screen, wide or tall. It is only news.
static void WriteLog(int level, const char *text, va_list values) {
    if (strncmp(text, "ANDROID: Window orientation", 27) == 0) return;
    int priority = level >= LOG_FATAL ? ANDROID_LOG_FATAL : level == LOG_ERROR ? ANDROID_LOG_ERROR : level == LOG_WARNING ? ANDROID_LOG_WARN : ANDROID_LOG_INFO;
    __android_log_vprint(priority, "GABRIEL", text, values);
    if (level >= LOG_FATAL) exit(EXIT_FAILURE);
}

JNIEXPORT void ANativeActivity_onCreate(ANativeActivity *activity, void *savedState, size_t savedStateSize) {
    SetTraceLogCallback(WriteLog);
    StartGlue(activity, savedState, savedStateSize);
    glueFocusChanged = activity->callbacks->onWindowFocusChanged;
    glueContentChanged = activity->callbacks->onContentRectChanged;
    glueDestroy = activity->callbacks->onDestroy;
    activity->callbacks->onWindowFocusChanged = OnFocusChanged;
    activity->callbacks->onContentRectChanged = OnContentChanged;
    activity->callbacks->onDestroy = OnDestroy;
    HideSystemBars(activity);
}
