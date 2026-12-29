// Every shader of the game. The same source runs on computers with OpenGL 2.1
// (GLSL 120), and on phones and in browsers with OpenGL ES 2.0 (GLSL ES 100).
#ifndef SHADERS_H
#define SHADERS_H

#include "core.h"

// The first lines of a shader. Only OpenGL ES asks for a precision.
#if defined(PLATFORM_ANDROID) || defined(PLATFORM_WEB)
#define SHADER_VERSION \
    "#version 100\n" \
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
#else
#define SHADER_VERSION "#version 120\n"
#endif

// SHADER_STAGE is SHADER_LIT at its best in every quality, for the hangar: one aircraft and no world around it.
typedef enum ShaderId { SHADER_LIT, SHADER_STAGE, SHADER_TERRAIN, SHADER_TREE, SHADER_TREE_FADE, SHADER_WATER, SHADER_SKY, SHADER_SPRITE, SHADER_DEPTH, SHADER_SCREEN, SHADER_COUNT } ShaderId;

// Texture units, expressed as raylib material maps so that DrawMesh() binds them.
#define MAP_NOISE MATERIAL_MAP_ALBEDO
#define MAP_DEPTH MATERIAL_MAP_METALNESS
#define MAP_SHADOW MATERIAL_MAP_ROUGHNESS

typedef struct Atmosphere {
    Vector3 sunDirection;       // Toward the sun or the moon.
    Vector3 sunColor, skyLight, groundLight, zenithColor, horizonColor;     // Linear colors.
    float visibility;           // Distance in meters where the haze hides everything.
    float cloudCover;           // 0..1, for the high clouds painted on the sky.
    float stars, moon;          // 0..1
    float exposure;
    float lamps;                // How strongly the runway and window lights glow.
    float depth;                // 0..1, how much of the sea shows far below the horizon.
} Atmosphere;

typedef struct FrameUniforms {
    Vector3 cameraPosition;
    float time;
    Matrix shadowMatrix;
    float shadowTexel;          // 1 / size of the shadow map.
    float shadowMode;           // 0 = none, 1 = shadow map, 2 = soft blob.
    Vector4 blob;               // Aircraft position and radius, for the blob shadow.
} FrameUniforms;

// Without `detail` the shaders leave out what a slow graphics card pays for and few players miss.
bool LoadGameShaders(int shadowTaps, bool detail);
void UnloadGameShaders(void);
Shader GetGameShader(ShaderId id);
void SetAtmosphere(const Atmosphere *atmosphere);
void SetFrameUniforms(const FrameUniforms *frame);
void SetUniformFloat(ShaderId id, const char *name, float value);
void SetUniformVec2(ShaderId id, const char *name, Vector2 value);
void SetUniformVec3(ShaderId id, const char *name, Vector3 value);

#endif
