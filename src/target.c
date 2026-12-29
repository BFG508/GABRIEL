#include "target.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "canvas.h"
#include "core.h"
#include "rlgl.h"
#include "shaders.h"

#if defined(PLATFORM_ANDROID)
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#elif defined(PLATFORM_WEB)
#include <GLES3/gl3.h>
#else
#include "external/glad.h"
#endif
#if !defined(GL_DEPTH_BITS)
#define GL_DEPTH_BITS 0x0D56        // Left out of glad because OpenGL 3 dropped it, but every driver answers.
#endif

#if defined(PLATFORM_ANDROID) || defined(PLATFORM_WEB)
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
// Every computer has them. OpenGL ES 2.0 does not, but almost every phone offers
// them: as an extension that costs nearly nothing, because the chip resolves each
// tile by itself, or with the functions of OpenGL ES 3, which a browser always has.
// The others use a filter.

#if defined(PLATFORM_ANDROID)
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_RGBA8 0x8058
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_MAX_SAMPLES 0x8D57       // The extension uses the same number.
static void (GL_APIENTRY *storeSamples)(GLenum target, GLsizei samples, GLenum format, GLsizei width, GLsizei height);
static void (GL_APIENTRY *attachSamples)(GLenum target, GLenum attachment, GLenum textureTarget, GLuint texture, GLint level, GLsizei samples);    // NULL without the extension.
static void (GL_APIENTRY *copySamples)(GLint x0, GLint y0, GLint x1, GLint y1, GLint toX0, GLint toY0, GLint toX1, GLint toY1, GLbitfield mask, GLenum filter);
static void (GL_APIENTRY *forgetSamples)(GLenum target, GLsizei count, const GLenum *attachments);
static GLenum deepFormat = GL_DEPTH_COMPONENT16;

static bool HasExtension(const char *name) {
    const char *all = (const char *)glGetString(GL_EXTENSIONS);
    return all != NULL && strstr(all, name) != NULL;
}

// `eglGetProcAddress` returns a pointer to any function, so each one is copied to its own type.
static void FindSamples(void) {
    static bool looked;
    if (looked) return;
    looked = true;
    const char *version = (const char *)glGetString(GL_VERSION);
    bool newer = version != NULL && strstr(version, "OpenGL ES 3") != NULL;
    if (newer || HasExtension("GL_OES_depth24")) deepFormat = GL_DEPTH_COMPONENT24;
    if (HasExtension("GL_EXT_discard_framebuffer")) *(void (**)(void))&forgetSamples = eglGetProcAddress("glDiscardFramebufferEXT");
    if (HasExtension("GL_EXT_multisampled_render_to_texture")) {
        *(void (**)(void))&storeSamples = eglGetProcAddress("glRenderbufferStorageMultisampleEXT");
        *(void (**)(void))&attachSamples = eglGetProcAddress("glFramebufferTexture2DMultisampleEXT");
        if (storeSamples != NULL && attachSamples != NULL) return;
    }
    storeSamples = NULL;
    attachSamples = NULL;
    if (!newer) return;
    *(void (**)(void))&storeSamples = eglGetProcAddress("glRenderbufferStorageMultisample");
    *(void (**)(void))&copySamples = eglGetProcAddress("glBlitFramebuffer");
}

static bool CanSample(void) { FindSamples(); return storeSamples != NULL && (attachSamples != NULL || copySamples != NULL); }
static bool ResolvesAlone(void) { return attachSamples != NULL; }
static void AttachSamples(GLuint texture, int samples) { attachSamples(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0, samples); }
static void ForgetDepth(void) { static const GLenum depth = GL_DEPTH_ATTACHMENT; if (forgetSamples != NULL) forgetSamples(GL_FRAMEBUFFER, 1, &depth); }
#else
#define deepFormat GL_DEPTH_COMPONENT24
#define storeSamples glRenderbufferStorageMultisample
#define copySamples glBlitFramebuffer
#if defined(PLATFORM_WEB)
static bool CanSample(void) { return true; }
#else
static bool CanSample(void) { return storeSamples != NULL && copySamples != NULL; }
#endif
static bool ResolvesAlone(void) { return false; }
static void AttachSamples(GLuint texture, int samples) { (void)texture; (void)samples; }
static void ForgetDepth(void) {}
#endif

bool HasCheapSamples(void) { return CanSample() && ResolvesAlone(); }

static GLuint samplesId, samplesColor, samplesDepth, samplesImage;
static int samplesWidth, samplesHeight, samplesCount;

static void UnloadSamples(void) {
    if (samplesId != 0) glDeleteFramebuffers(1, &samplesId);
    if (samplesColor != 0) glDeleteRenderbuffers(1, &samplesColor);
    if (samplesDepth != 0) glDeleteRenderbuffers(1, &samplesDepth);
    samplesId = samplesColor = samplesDepth = samplesImage = 0;
    samplesWidth = samplesHeight = samplesCount = 0;
}

static bool PrepareSamples(int width, int height, int samples) {
    if (!CanSample()) return false;
    GLint most = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &most);
    if (samples > most) samples = most;
    if (samples < 2) return false;
    if (samplesWidth == width && samplesHeight == height && samplesCount == samples && samplesImage == image.texture.id) return samplesId != 0;
    UnloadSamples();
    samplesWidth = width;
    samplesHeight = height;
    samplesCount = samples;
    samplesImage = image.texture.id;
    glGenRenderbuffers(1, &samplesDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, samplesDepth);
    storeSamples(GL_RENDERBUFFER, samples, deepFormat, width, height);
    if (!ResolvesAlone()) {
        glGenRenderbuffers(1, &samplesColor);
        glBindRenderbuffer(GL_RENDERBUFFER, samplesColor);
        storeSamples(GL_RENDERBUFFER, samples, GL_RGBA8, width, height);
    }
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glGenFramebuffers(1, &samplesId);
    glBindFramebuffer(GL_FRAMEBUFFER, samplesId);
    if (ResolvesAlone()) AttachSamples(image.texture.id, samples);
    else glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, samplesColor);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, samplesDepth);
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!complete) {
        glDeleteFramebuffers(1, &samplesId);
        samplesId = 0;
    }
    return complete;
}

static void ResolveSamples(void) {
    ForgetDepth();
    if (ResolvesAlone()) return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, samplesId);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, image.id);
    copySamples(0, 0, usedWidth, usedHeight, 0, 0, usedWidth, usedHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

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
        UnloadSamples();
        if (image.id != 0) UnloadRenderTexture(image);
        image = LoadRenderTexture(width, height);
        SetTextureFilter(image.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(image.texture, TEXTURE_WRAP_CLAMP);
    }
    finish = samples > 1 && PrepareSamples(width, height, samples) ? FINISH_SAMPLES : samples > 0 ? FINISH_FILTER : FINISH_PLAIN;
    RenderTexture2D target = image;
    if (finish == FINISH_SAMPLES) target.id = samplesId;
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
    UnloadSamples();
    if (image.id != 0) UnloadRenderTexture(image);
    if (snapshot.id != 0) UnloadTexture(snapshot);
    image = (RenderTexture2D){ 0 };
    snapshot = (Texture2D){ 0 };
    snapshotReady = false;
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

#if defined(PLATFORM_WEB)
// A browser does not wait in glFinish(), but it has to finish the image to read a pixel of it.
void WaitForGraphics(void) {
    unsigned char pixel[4];
    GLint reading = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &reading);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);      // Nobody can read from an image with several samples.
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)reading);
}
#else
void WaitForGraphics(void) { glFinish(); }
#endif

int GetGraphicsId(void) {
    const GLenum names[2] = { GL_RENDERER, GL_VERSION };
    unsigned int sum = 2166136261U;
    for (int i = 0; i < 2; i++) {
        const unsigned char *text = glGetString(names[i]);
        while (text != NULL && *text != '\0') sum = (sum ^ *text++) * 16777619U;
    }
    return (int)(sum % 1000000U);
}
