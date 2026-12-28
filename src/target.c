#include "target.h"

#include <math.h>
#include <stddef.h>

#include "canvas.h"
#include "core.h"
#include "rlgl.h"
#include "shaders.h"

#if defined(PLATFORM_ANDROID)
#include <GLES2/gl2.h>
#else
#include "external/glad.h"
#endif
#if !defined(GL_DEPTH_BITS)
#define GL_DEPTH_BITS 0x0D56        // Left out of glad because OpenGL 3 dropped it, but every driver answers.
#endif

#if defined(PLATFORM_ANDROID)
bool CanDrawOffscreen(void) { return true; }
#else
// OpenGL 3.0 has it, and older drivers may offer it as an extension.
bool CanDrawOffscreen(void) { return glGenFramebuffers != NULL && glFramebufferTexture2D != NULL; }
#endif

static RenderTexture2D image;           // What the screen shows.
static int usedWidth, usedHeight;       // The part of it that holds the scene.
static enum { FINISH_DIRECT, FINISH_PLAIN, FINISH_FILTER, FINISH_SAMPLES } finish;   // How the image reaches the screen.
static Texture2D snapshot;
static bool snapshotReady;

// --- Several samples per pixel ---------------------------------------------
// OpenGL ES 2.0 has no such thing, so phones smooth the edges with a filter.

#if defined(PLATFORM_ANDROID)
static bool PrepareSamples(int width, int height, int samples) { (void)width; (void)height; (void)samples; return false; }
static unsigned int GetSamplesId(void) { return 0; }
static void ResolveSamples(void) {}
static void UnloadSamples(void) {}
#else
static GLuint samplesId, samplesColor, samplesDepth;
static int samplesWidth, samplesHeight, samplesCount;

static void UnloadSamples(void) {
    if (samplesId != 0) glDeleteFramebuffers(1, &samplesId);
    if (samplesColor != 0) glDeleteRenderbuffers(1, &samplesColor);
    if (samplesDepth != 0) glDeleteRenderbuffers(1, &samplesDepth);
    samplesId = samplesColor = samplesDepth = 0;
    samplesWidth = samplesHeight = samplesCount = 0;
}

static bool PrepareSamples(int width, int height, int samples) {
    if (glRenderbufferStorageMultisample == NULL || glBlitFramebuffer == NULL) return false;
    GLint most = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &most);
    if (samples > most) samples = most;
    if (samplesWidth == width && samplesHeight == height && samplesCount == samples) return samplesId != 0;
    UnloadSamples();
    samplesWidth = width;
    samplesHeight = height;
    samplesCount = samples;
    glGenRenderbuffers(1, &samplesColor);
    glBindRenderbuffer(GL_RENDERBUFFER, samplesColor);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, width, height);
    glGenRenderbuffers(1, &samplesDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, samplesDepth);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, width, height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glGenFramebuffers(1, &samplesId);
    glBindFramebuffer(GL_FRAMEBUFFER, samplesId);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, samplesColor);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, samplesDepth);
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!complete) {
        glDeleteFramebuffers(1, &samplesId);
        samplesId = 0;
    }
    return complete;
}

static unsigned int GetSamplesId(void) { return samplesId; }

static void ResolveSamples(void) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, samplesId);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, image.id);
    glBlitFramebuffer(0, 0, usedWidth, usedHeight, 0, 0, usedWidth, usedHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}
#endif

// --- Scene -----------------------------------------------------------------

static bool HasDeepScreen(void) {
    static GLint bits = -1;         // With 16 bits, the far mountains would show through each other.
    if (bits < 0) glGetIntegerv(GL_DEPTH_BITS, &bits);
    return bits >= 24;
}

void BeginSceneTarget(int lines, float share, int samples) {
    FlushCanvas();
    // A phone can report an empty window for a moment while it turns around.
    int fullWidth = GetRenderWidth() > 0 ? GetRenderWidth() : 1, fullHeight = GetRenderHeight() > 0 ? GetRenderHeight() : 1;
    float scale = lines > 0 && lines < fullHeight ? (float)lines / (float)fullHeight : 1.0f;
    int width = (int)fmaxf(roundf((float)fullWidth * scale), 1.0f), height = (int)fmaxf(roundf((float)fullHeight * scale), 1.0f);
    usedWidth = (int)ClampF(roundf((float)width * share), 1.0f, (float)width);
    usedHeight = (int)ClampF(roundf((float)height * share), 1.0f, (float)height);
    if (samples == 0 && usedWidth == fullWidth && usedHeight == fullHeight && HasDeepScreen()) {
        finish = FINISH_DIRECT;     // Nothing to change on the way, so the scene goes straight to the screen.
        return;
    }
    if (image.id == 0 || image.texture.width != width || image.texture.height != height) {
        if (image.id != 0) UnloadRenderTexture(image);
        image = LoadRenderTexture(width, height);
        SetTextureFilter(image.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(image.texture, TEXTURE_WRAP_CLAMP);
    }
    finish = samples > 1 && PrepareSamples(width, height, samples) ? FINISH_SAMPLES : samples > 0 ? FINISH_FILTER : FINISH_PLAIN;
    RenderTexture2D target = image;
    if (finish == FINISH_SAMPLES) target.id = GetSamplesId();
    BeginTextureMode(target);
    rlViewport(0, 0, usedWidth, usedHeight);
}

void EndSceneTarget(void) {
    rlDrawRenderBatchActive();
    if (finish == FINISH_DIRECT) return;
    if (finish == FINISH_SAMPLES) ResolveSamples();
    EndTextureMode();
    if (finish == FINISH_FILTER) {
        SetUniformVec2(SHADER_SCREEN, "texel", (Vector2){ 1.0f / (float)image.texture.width, 1.0f / (float)image.texture.height });
        BeginShaderMode(GetGameShader(SHADER_SCREEN));
    }
    rlDisableColorBlend();
    DrawTexturePro(image.texture, (Rectangle){ 0.0f, 0.0f, (float)usedWidth, -(float)usedHeight }, (Rectangle){ 0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight() }, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    rlDrawRenderBatchActive();
    if (finish == FINISH_FILTER) EndShaderMode();
    rlEnableColorBlend();
}

void UnloadTargets(void) {
    if (image.id != 0) UnloadRenderTexture(image);
    if (snapshot.id != 0) UnloadTexture(snapshot);
    image = (RenderTexture2D){ 0 };
    snapshot = (Texture2D){ 0 };
    snapshotReady = false;
    UnloadSamples();
}

// --- Snapshots -------------------------------------------------------------

void TakeSnapshot(void) {
    int width = GetRenderWidth(), height = GetRenderHeight();
    if (width <= 0 || height <= 0) return;
    FlushCanvas();
    rlDrawRenderBatchActive();
    if (snapshot.id == 0 || snapshot.width != width || snapshot.height != height) {
        if (snapshot.id != 0) UnloadTexture(snapshot);
        // Without transparency, because some phones have none on the screen to copy.
        snapshot = (Texture2D){ rlLoadTexture(NULL, width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8, 1), width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8 };
        SetTextureFilter(snapshot, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(snapshot, TEXTURE_WRAP_CLAMP);
    }
    glBindTexture(GL_TEXTURE_2D, snapshot.id);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, width, height);
    glBindTexture(GL_TEXTURE_2D, 0);
    snapshotReady = true;
}

bool HasSnapshot(void) { return snapshotReady && snapshot.width == GetRenderWidth() && snapshot.height == GetRenderHeight(); }

void DrawSnapshot(float alpha) {
    if (!HasSnapshot()) return;
    FlushCanvas();
    Rectangle source = { 0.0f, 0.0f, (float)snapshot.width, -(float)snapshot.height };
    DrawTexturePro(snapshot, source, (Rectangle){ 0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight() }, (Vector2){ 0.0f, 0.0f }, 0.0f, Fade(WHITE, alpha));
}

void WaitForGraphics(void) { glFinish(); }

int GetGraphicsId(void) {
    const GLenum names[2] = { GL_RENDERER, GL_VERSION };
    unsigned int sum = 2166136261U;
    for (int i = 0; i < 2; i++) {
        const unsigned char *text = glGetString(names[i]);
        while (text != NULL && *text != '\0') sum = (sum ^ *text++) * 16777619U;
    }
    return (int)(sum % 1000000U);
}
