#include "shaders.h"

#include <stdio.h>
#include <string.h>

#include "platform.h"

#define VERTEX_HEADER \
    SHADER_VERSION \
    "#define INPUT attribute\n" \
    "#define VARYING varying\n"
#define FRAGMENT_HEADER \
    SHADER_VERSION \
    "#define VARYING varying\n" \
    "#define TEXTURE texture2D\n" \
    "#define OUTPUT gl_FragColor\n"

// --- Shared code -----------------------------------------------------------

static const char common[] =
    "uniform vec3 sunDirection, sunColor, skyLight, groundLight, zenithColor, horizonColor, cameraPosition;\n"
    "uniform float visibility, time, exposure, lamps, deep;\n"
    "vec3 SkyColor(vec3 d) {\n"
    "    float h = clamp(d.y, 0.0, 1.0);\n"
    "    float low = (1.0 - h) * (1.0 - h);\n"
    "    vec3 c = mix(zenithColor, horizonColor, low * low);\n"
    "    float s = max(dot(d, sunDirection), 0.0);\n"
    "    float wide = s * s * s * s * s * s;\n"
    "    return c + sunColor * (0.05 * wide + 0.10 * pow(wide, 10.0)) * (1.0 - 0.6 * h);\n"
    "}\n"
    "vec3 AirColor(vec3 d) {\n"               // The sky, or the sea far below the horizon when the flight is very high.
    "    vec3 c = SkyColor(normalize(vec3(d.x, max(d.y, 0.0), d.z)));\n"
    "    vec3 sea = mix(horizonColor, zenithColor * 0.5 + horizonColor * vec3(0.04, 0.10, 0.20), smoothstep(0.02, 0.40, -d.y));\n"
    "    return mix(c, sea, deep * step(d.y, 0.0));\n"
    "}\n"
    "vec4 GetHaze(vec3 position) {\n"         // Color of the air and how much of it there is on the way.
    "    vec3 ray = position - cameraPosition;\n"
    "    float d = length(ray);\n"
    "    float k = d / visibility;\n"
    "    float f = clamp((1.0 - exp(-2.2 * k * sqrt(k) - 0.35 * k)) * 1.08, 0.0, 1.0);\n"
    "    vec2 side = abs(position.xz);\n"         // From very high the edge of the map would show, so it fades out.
    "    f = max(f, deep * smoothstep(6500.0, 10000.0, max(side.x, side.y)) * smoothstep(2000.0, 5000.0, d));\n"
    "    return vec4(AirColor(ray / max(d, 0.001)), f);\n"
    "}\n"
    "vec3 ApplyHaze(vec3 color, vec3 position) {\n"
    "    vec4 haze = GetHaze(position);\n"
    "    return mix(color, haze.rgb, haze.a);\n"
    "}\n"
    "vec3 Film(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }\n"
    "vec4 Finish(vec3 color, float alpha) {\n"
    "    vec3 x = color * exposure;\n"
    "    float peak = max(max(x.r, x.g), max(x.b, 0.0001));\n"
    "    vec3 pure = x * (Film(vec3(peak)).r / peak);\n"       // Keeps the hue of bright colors.
    "    return vec4(sqrt(mix(Film(x), pure, 0.65)), alpha);\n"
    "}\n";

static const char shadows[] =
    "uniform sampler2D shadowMap;\n"
    "uniform mat4 shadowMatrix;\n"
    "uniform float shadowTexel, shadowMode;\n"
    "uniform vec4 blob;\n"
    "float Unpack(vec4 v) { return dot(v, vec4(1.0, 1.0 / 255.0, 1.0 / 65025.0, 1.0 / 16581375.0)); }\n"
    "float Lit(vec2 uv, float depth) { return step(depth, Unpack(TEXTURE(shadowMap, uv))); }\n"
    "float Shadow(vec3 p, float facing) {\n"
    "    if (shadowMode > 1.5) {\n"       // Soft blob: distance to the line that joins the aircraft and the sun.
    "        vec3 v = blob.xyz - p;\n"
    "        float along = dot(v, sunDirection);\n"
    "        float d = length(v - sunDirection * along) / blob.w;\n"
    "        return along > 0.4 * blob.w ? mix(0.35, 1.0, smoothstep(0.25, 1.0, d)) : 1.0;\n"
    "    }\n"
    "    if (shadowMode < 0.5) return 1.0;\n"
    "    vec3 c = (shadowMatrix * vec4(p, 1.0)).xyz * 0.5 + 0.5;\n"
    "    vec2 e = abs(c.xy - 0.5) * 2.0;\n"
    "    float edge = max(e.x, e.y);\n"
    "    if (edge > 0.98 || c.z > 0.999) return 1.0;\n"
    "    float lean = min(sqrt(max(1.0 - facing * facing, 0.0)) / max(facing, 0.05), 12.0);\n"
    "    float depth = c.z - 0.00005 - 0.00009 * lean;\n"
    "#if SHADOW_TAPS > 4\n"
    "    float sum = 0.0;\n"
    "    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) sum += Lit(c.xy + vec2(float(x), float(y)) * shadowTexel * 0.9, depth);\n"
    "    sum /= 9.0;\n"
    "#else\n"
    "    float sum = 0.25 * (Lit(c.xy + vec2(-0.5, -0.5) * shadowTexel, depth) + Lit(c.xy + vec2(0.5, -0.5) * shadowTexel, depth)\n"
    "        + Lit(c.xy + vec2(-0.5, 0.5) * shadowTexel, depth) + Lit(c.xy + vec2(0.5, 0.5) * shadowTexel, depth));\n"
    "#endif\n"
    "    return mix(sum, 1.0, smoothstep(0.80, 0.98, edge));\n"
    "}\n";

// --- Lit: aircraft, buildings, ships, trees, rings -------------------------

static const char litVertex[] =
    "INPUT vec3 vertexPosition;\nINPUT vec3 vertexNormal;\nINPUT vec2 vertexTexCoord;\nINPUT vec4 vertexColor;\n"
    "uniform mat4 mvp, matModel;\n"
    "uniform vec3 cameraPosition;\n"
    "uniform float depthBias;\n"
    "VARYING vec3 worldPosition;\nVARYING vec3 worldNormal;\nVARYING vec3 place;\nVARYING vec3 side;\nVARYING vec2 surface;\nVARYING vec4 paint;\n"
    "void main() {\n"
    "    place = vertexPosition;\n"
    "    side = vertexNormal;\n"
    "    vec4 local = vec4(vertexPosition, 1.0);\n"
    "    vec4 world = matModel * local;\n"
    "    worldPosition = world.xyz;\n"
    "    worldNormal = mat3(matModel[0].xyz, matModel[1].xyz, matModel[2].xyz) * vertexNormal;\n"
    "    surface = vertexTexCoord;\n"
    "    paint = vertexColor;\n"
    "    gl_Position = mvp * local;\n"
    "    gl_Position.z -= depthBias;\n"
    "}\n";

static const char litFragment[] =
    "VARYING vec3 worldPosition;\nVARYING vec3 worldNormal;\nVARYING vec3 place;\nVARYING vec3 side;\nVARYING vec2 surface;\nVARYING vec4 paint;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform sampler2D noiseMap;\n"
    "uniform float grain, panel, lined;\n"
    "uniform vec3 lining;\n"
    "void main() {\n"
    "    vec4 base = paint * colDiffuse;\n"
    "    if (lined > 0.0) base.rgb = lining * colDiffuse.rgb;\n"      // The hangar shows the skin from behind.
    "    vec3 albedo = base.rgb * base.rgb;\n"
    "    if (grain > 0.0) {\n"            // Worn asphalt.
    "        float wear = TEXTURE(noiseMap, worldPosition.xz / 37.0).r * 0.6 + TEXTURE(noiseMap, worldPosition.xz / 7.0).g * 0.4;\n"
    "        albedo *= 1.0 + grain * (wear - 0.5) * 1.5;\n"
    "    }\n"
    "    float gloss = surface.x, reach = distance(cameraPosition, worldPosition);\n"
    "    if (panel > 0.0 && surface.y < 0.01 && lined < 0.5) {\n"
    // The skin of an aircraft: each panel has its own tone, thin joints with
    // rivets between them, and dirt that the air drags backward.
    "        float across = abs(side.y) > 0.62 ? place.x : place.y + 0.37 * panel;\n"
    "        vec2 at = vec2(across / panel * 1.6, place.z / panel);\n"
    "        float shift = fract(sin(floor(at.x) * 91.7) * 437.5);\n"
    "        at.y = at.y * (0.65 + 0.6 * shift) + shift * 7.0;\n"
    "        vec2 cell = floor(at), edge = abs(fract(at) - 0.5);\n"
    "        float tone = fract(sin(dot(cell, vec2(12.99, 78.23))) * 437.5);\n"
    "        float dirt = TEXTURE(noiseMap, vec2(across * 0.9, place.z * 0.11)).r * 0.6 + TEXTURE(noiseMap, vec2(across, place.z) * 0.31).g * 0.4;\n"
    "        float skin = smoothstep(0.16, 0.19, gloss) - smoothstep(0.80, 0.95, gloss), near = 1.0 - smoothstep(14.0, 55.0, reach / panel);\n"
    "        float line = max(smoothstep(0.480, 0.494, edge.x), smoothstep(0.487, 0.497, edge.y));\n"
    "        float worn = skin * mix(1.25, 0.55, clamp(gloss * 1.6, 0.0, 1.0));\n"
    "        albedo *= 1.0 + worn * ((tone - 0.5) * 0.16 + (dirt - 0.5) * 0.45) - worn * near * line * 0.17;\n"
    "        gloss *= 1.0 - worn * 0.35 * dirt;\n"
    "    }\n"
    "    vec3 n = normalize(worldNormal);\n"
    "    vec3 v = normalize(cameraPosition - worldPosition);\n"
    "    if (dot(n, v) < 0.0) n = -n;\n"
    "    float facing = max(dot(n, sunDirection), 0.0);\n"
    // Curved skins are made of flat pieces: step off them where the light only grazes.
    "    float shadow = facing > 0.0 ? Shadow(worldPosition + n * 0.10 * (1.0 - facing), facing) : 0.0;\n"
    "    vec3 ambient = mix(groundLight, skyLight, n.y * 0.5 + 0.5);\n"
    "    vec3 color = albedo * (ambient + sunColor * facing * shadow);\n"
    "    vec3 h = normalize(v + sunDirection);\n"
    "    float power = mix(10.0, 260.0, gloss * gloss);\n"
    "    float shine = pow(max(dot(n, h), 0.0), power) * mix(0.03, 1.6, gloss * gloss);\n"
    "    color += sunColor * shine * shadow;\n"
    "    float fresnel = mix(0.02, 0.10, gloss) + 0.75 * gloss * pow(1.0 - max(dot(n, v), 0.0), 4.0);\n"
    "    vec3 r = reflect(-v, n);\n"
    "#ifdef DETAIL\n"
    "    vec3 mirror = r.y > 0.0 ? SkyColor(r) : mix(horizonColor, groundLight, min(-r.y * 4.0, 1.0));\n"
    "#else\n"
    "    vec3 mirror = r.y > 0.0 ? mix(horizonColor, zenithColor, r.y) : horizonColor;\n"
    "#endif\n"
    "    color = mix(color, mirror, fresnel * gloss);\n"
    "    float glow = surface.y * (surface.y > 0.75 ? 1.0 : lamps);\n"      // Weak glows are lamps that wake up at night.
    "    color = mix(color, albedo * 2.6, clamp(glow, 0.0, 1.0));\n"
    // Glass shows what is behind it, except where it mirrors the sky or the sun.
    "    float alpha = base.a < 1.0 ? clamp(base.a + fresnel * gloss + shine * shadow, 0.0, 1.0) : 1.0;\n"
    "    OUTPUT = Finish(ApplyHaze(color, worldPosition), alpha);\n"
    "}\n";

// --- Terrain ---------------------------------------------------------------

// The ground slides toward its next, simpler level of detail before the change.
static const char terrainVertex[] =
    "INPUT vec3 vertexPosition;\nINPUT float vertexTangent;\nINPUT vec4 vertexNormal;\nINPUT vec4 vertexColor;\nINPUT vec4 vertexTexCoord2;\n"
    "uniform mat4 mvp;\n"
    "uniform float slide;\n"
    "VARYING vec3 worldPosition;\nVARYING vec3 worldNormal;\nVARYING vec4 paint;\nVARYING vec4 haze;\n"
    "void main() {\n"
    "    worldPosition = vec3(vertexPosition.x, mix(vertexPosition.y, vertexTangent, slide), vertexPosition.z);\n"
    "    vec2 slope = mix(vertexNormal.xy, vertexNormal.zw, slide) * 8.0;\n"
    "    worldNormal = vec3(slope.x, 1.0, slope.y);\n"
    "    paint = mix(vertexColor, vertexTexCoord2, slide);\n"
    "    haze = GetHaze(worldPosition);\n"
    "    gl_Position = mvp * vec4(worldPosition, 1.0);\n"
    "}\n";

// Vertex color: r = woods, g = sunlight that the mountains let through, b = open sky, a = farmland.
static const char terrainFragment[] =
    "VARYING vec3 worldPosition;\nVARYING vec3 worldNormal;\nVARYING vec4 paint;\nVARYING vec4 haze;\n"
    "uniform sampler2D noiseMap;\n"
    "uniform vec3 grassLight, grassDark, woodColor, rockLight, rockDark, shoreColor, snowColor;\n"
    "uniform float snowLine, shoreLine, strata, slopeLimit;\n"
    "float Hash(vec2 p) { return fract(sin(dot(mod(p, 289.0), vec2(12.9898, 78.233))) * 43758.5453); }\n"
    "void main() {\n"
    "    vec2 p = worldPosition.xz;\n"
    "    float d = distance(worldPosition, cameraPosition);\n"
    "    vec4 wide = TEXTURE(noiseMap, p / 2300.0);\n"
    "    vec4 mid = TEXTURE(noiseMap, p / 310.0 + 0.37);\n"
    "    vec3 n = normalize(worldNormal);\n"
    "    float slope = 1.0 - n.y;\n"
    "#ifdef DETAIL\n"
    "    vec4 fine = TEXTURE(noiseMap, p / 26.0);\n"
    "    float near = 1.0 - smoothstep(60.0, 1100.0, d);\n"
    "    vec2 bump = (mid.ba - 0.5) * (0.55 + 1.6 * slope) + (fine.ba - 0.5) * 0.7 * near;\n"
    "    n = normalize(n + vec3(bump.x, 0.0, bump.y));\n"
    "#else\n"
    "    vec4 fine = vec4(0.5);\n"
    "    float near = 0.0;\n"
    "#endif\n"
    "    float vary = wide.r * 0.6 + mid.r * 0.4;\n"
    "    vec3 color = mix(grassDark, grassLight, smoothstep(0.30, 0.70, vary));\n"
    "    if (paint.a > 0.02) {\n"          // A patchwork of crops.
    "        vec2 q = mat2(0.94, 0.34, -0.34, 0.94) * p / vec2(210.0, 130.0);\n"
    "        q.x += Hash(vec2(floor(q.y), 7.0));\n"
    "        vec2 cell = floor(q), f = fract(q);\n"
    "        float id = Hash(cell);\n"
    "        vec3 crop = id < 0.35 ? grassLight * 1.12 : (id < 0.6 ? grassDark * 1.15 : (id < 0.8 ? vec3(0.40, 0.34, 0.12) : vec3(0.24, 0.17, 0.09)));\n"
    "        float rows = 0.94 + 0.06 * sin((id > 0.5 ? q.x * 210.0 : q.y * 130.0) * 1.3) * (1.0 - smoothstep(150.0, 900.0, d));\n"
    "        vec2 e = min(f, 1.0 - f) * vec2(210.0, 130.0);\n"
    "        float hedge = smoothstep(2.0, 5.0, min(e.x, e.y));\n"
    "        color = mix(color, mix(woodColor * 1.2, crop * rows, hedge), paint.a);\n"
    "    }\n"
    "    color = mix(color, woodColor * (0.75 + 0.5 * fine.r), paint.r * 0.85);\n"
    "    float edge = slope + (mid.r - 0.5) * 0.16 + (wide.g - 0.5) * 0.06;\n"
    "    vec3 rock = mix(rockDark, rockLight, mid.g * 0.7 + fine.r * 0.3);\n"
    "    if (strata > 0.0) {\n"            // Layered desert rock.
    "        float h = worldPosition.y + (wide.r - 0.5) * 60.0 + (mid.r - 0.5) * 10.0;\n"
    "        float bands = 0.5 + 0.5 * sin(h * 0.21) * sin(h * 0.083 + 1.0);\n"
    "        rock = mix(rock, mix(rockDark, rockLight, bands), strata);\n"
    "    }\n"
    "    color = mix(color, rock, smoothstep(slopeLimit, slopeLimit + 0.10, edge));\n"
    "    if (worldPosition.y < shoreLine + 3.0) color = mix(shoreColor, color, smoothstep(shoreLine * 0.5, shoreLine, worldPosition.y + (mid.r - 0.5) * 4.0));\n"
    "    if (snowLine < 5000.0) {\n"
    "        float snow = smoothstep(snowLine - 90.0, snowLine + 90.0, worldPosition.y + (wide.r - 0.5) * 420.0 + (mid.r - 0.5) * 120.0);\n"
    "        color = mix(color, snowColor, snow * (1.0 - smoothstep(0.30, 0.46, edge)));\n"
    "    }\n"
    "    color *= 0.80 + 0.40 * mix(mid.g, fine.g, near * 0.6);\n"
    "    float facing = max(dot(n, sunDirection), 0.0);\n"
    "    float shadow = Shadow(worldPosition, facing) * paint.g;\n"
    "    vec3 ambient = mix(groundLight, skyLight, n.y * 0.5 + 0.5) * (0.45 + 0.55 * paint.b);\n"
    "    vec3 lit = color * (ambient + sunColor * facing * shadow);\n"
    "    OUTPUT = Finish(mix(lit, haze.rgb, haze.a), 1.0);\n"
    "}\n";

// --- Trees -----------------------------------------------------------------

// The light is worked out at each corner, because leaves are matte and small.
static const char treeVertex[] =
    "INPUT vec3 vertexPosition;\nINPUT vec3 vertexNormal;\nINPUT float vertexTexCoord;\nINPUT vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform float growRange;\n"
    "VARYING vec3 worldPosition;\nVARYING vec3 shade;\nVARYING vec4 sunny;\nVARYING vec4 haze;\n"
    "void main() {\n"
    // Trees grow slowly out of the ground as they come nearer. At first they are smaller than a pixel.
    "    float wither = smoothstep(growRange * 0.45, growRange, distance(vertexPosition.xz, cameraPosition.xz));\n"
    "    worldPosition = vertexPosition - vec3(0.0, vertexTexCoord * 32.0 * wither, 0.0);\n"
    "    vec3 n = normalize(vertexNormal), albedo = vertexColor.rgb * vertexColor.rgb;\n"
    "    float facing = max(dot(n, sunDirection), 0.0);\n"
    "    shade = albedo * mix(groundLight, skyLight, n.y * 0.5 + 0.5);\n"
    "    sunny = vec4(albedo * sunColor * facing, facing);\n"
    "    haze = GetHaze(worldPosition);\n"
    "    gl_Position = mvp * vec4(worldPosition, 1.0);\n"
    "}\n";

static const char treeFragment[] =
    "VARYING vec3 worldPosition;\nVARYING vec3 shade;\nVARYING vec4 sunny;\nVARYING vec4 haze;\n"
    "#ifdef FADE\n"
    "uniform vec2 keep;\n"
    "#endif\n"
    "void main() {\n"
    "#ifdef FADE\n"                           // Two kinds of tree share the pixels while one replaces the other.
    "    float pattern = fract(52.98 * fract(dot(floor(gl_FragCoord.xy), vec2(0.06711, 0.00584))));\n"
    "    if (pattern < keep.x || pattern >= keep.y) discard;\n"
    "#endif\n"
    "#ifdef DETAIL\n"
    "    vec3 color = shade + sunny.rgb * Shadow(worldPosition, sunny.a);\n"
    "#else\n"
    "    vec3 color = shade + sunny.rgb;\n"
    "#endif\n"
    "    OUTPUT = Finish(mix(color, haze.rgb, haze.a), 1.0);\n"
    "}\n";

// --- Water -----------------------------------------------------------------

static const char waterVertex[] =
    "INPUT vec3 vertexPosition;\n"
    "uniform mat4 mvp, matModel;\n"
    "VARYING vec3 worldPosition;\n"
    "void main() {\n"
    "    worldPosition = (matModel * vec4(vertexPosition, 1.0)).xyz;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char waterFragment[] =
    "VARYING vec3 worldPosition;\n"
    "uniform sampler2D noiseMap, depthMap;\n"
    "uniform float mapSize, roughness;\n"
    "uniform vec3 shallowColor, deepColor;\n"
    "void main() {\n"
    "    vec2 p = worldPosition.xz;\n"
    "    float d = distance(worldPosition, cameraPosition);\n"
    "    vec4 a = TEXTURE(noiseMap, p / 190.0 + vec2(time * 0.010, time * 0.006));\n"
    "    vec4 b = TEXTURE(noiseMap, p / 47.0 - vec2(time * 0.021, time * 0.013));\n"
    "    vec4 c = TEXTURE(noiseMap, p / 1300.0 + vec2(time * 0.002));\n"
    "    vec2 waves = (a.ba - 0.5) * 0.9 + (b.ba - 0.5) * 0.8 / (1.0 + d / 350.0) + (c.ba - 0.5) * 0.5;\n"
    "    vec3 n = normalize(vec3(waves.x * roughness, 1.0, waves.y * roughness));\n"
    "    vec3 v = normalize(cameraPosition - worldPosition);\n"
    "    vec2 uv = p / mapSize + 0.5;\n"
    "    float depth = (0.8 - TEXTURE(depthMap, clamp(uv, 0.002, 0.998)).r) * 25.0;\n"
    "    if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) depth = 20.0;\n"
    "    vec3 body = mix(shallowColor, deepColor, smoothstep(0.0, 12.0, depth));\n"
    "    float shadow = Shadow(worldPosition, 1.0);\n"
    "    body *= skyLight + sunColor * 0.35 * shadow;\n"
    "    float fresnel = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);\n"
    "    vec3 r = reflect(-v, n);\n"
    "    r.y = abs(r.y);\n"
    "    vec3 color = mix(body, SkyColor(r), clamp(fresnel, 0.0, 0.85));\n"
    "    vec3 h = normalize(v + sunDirection);\n"
    "    color += sunColor * pow(max(dot(n, h), 0.0), 240.0) * 2.2 * shadow;\n"
    "    float surf = sin(depth * 2.4 - time * 0.9 + a.r * 7.0) * 0.5 + 0.5;\n"
    "    float foam = (1.0 - smoothstep(0.2, 2.6, depth)) * smoothstep(0.35, 0.75, surf * 0.6 + b.r * 0.5);\n"
    "    foam += smoothstep(0.74, 0.86, a.r * 0.5 + b.r * 0.5) * clamp(roughness - 0.6, 0.0, 1.0);\n"
    "    color = mix(color, (skyLight + sunColor * 0.5) * 0.75, clamp(foam, 0.0, 1.0) * 0.8);\n"
    "    float alpha = mix(0.55, 1.0, smoothstep(0.0, 5.0, depth));\n"
    "    OUTPUT = Finish(ApplyHaze(color, worldPosition), max(alpha, clamp(d / 3000.0, 0.0, 1.0)));\n"
    "}\n";

// --- Sky -------------------------------------------------------------------

static const char skyVertex[] =
    "INPUT vec3 vertexPosition;\n"
    "uniform mat4 mvp;\n"
    "VARYING vec3 direction;\n"
    "void main() {\n"
    "    direction = vertexPosition;\n"
    "    vec4 position = mvp * vec4(vertexPosition, 1.0);\n"
    // Almost at the far end, so that anything nearer hides it. Exactly there, the rounding of a graphics
    // card may leave a whole triangle beyond it, and then a part of the sky is black.
    "    gl_Position = vec4(position.xy, position.w * 0.999998, position.w);\n"
    "}\n";

static const char skyFragment[] =
    "VARYING vec3 direction;\n"
    "uniform sampler2D noiseMap;\n"
    "uniform float cloudCover, stars, moon;\n"
    "float Hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }\n"
    "void main() {\n"
    "    vec3 d = normalize(direction);\n"
    "    vec3 color = AirColor(d);\n"
    "    float s = max(dot(d, sunDirection), 0.0);\n"
    "    if (stars > 0.0) {\n"
    "        vec2 q = vec2(atan(d.z, d.x) * 90.0, d.y * 120.0);\n"
    "        float id = Hash(floor(q));\n"
    "        float dotShape = 1.0 - smoothstep(0.02, 0.10 + 0.16 * Hash(floor(q) + 9.0), length(fract(q) - 0.5));\n"
    "        color += vec3(0.8, 0.9, 1.0) * dotShape * step(0.965, id) * stars * smoothstep(0.02, 0.35, d.y) * (0.4 + 0.6 * Hash(floor(q) + 3.0));\n"
    "    }\n"
    "    float disc = moon > 0.5 ? smoothstep(0.99965, 0.99975, s) * 6.0 : smoothstep(0.99955, 0.99985, s) * 14.0 + pow(s, 900.0) * 1.5;\n"
    "    float veil = 0.0;\n"
    "    if (d.y > 0.015) {\n"
    "        vec2 q = d.xz / (d.y + 0.12);\n"
    "        float low = TEXTURE(noiseMap, q * 0.09 + vec2(time * 0.0004, 0.1)).r;\n"
    "        float high = TEXTURE(noiseMap, q * vec2(0.31, 0.23) - vec2(time * 0.0007, 0.0)).r;\n"
    "        float shape = low * 0.65 + high * 0.35;\n"
    "        veil = smoothstep(0.74 - 0.5 * cloudCover, 1.02 - 0.45 * cloudCover, shape) * smoothstep(0.015, 0.22, d.y) * step(0.01, cloudCover);\n"
    "        vec3 lit = horizonColor * 0.75 + skyLight * 0.25 + sunColor * (0.10 + 0.35 * pow(s, 10.0));\n"
    "        color = mix(color, lit, veil * 0.85);\n"
    "    }\n"
    "    color += sunColor * disc * (1.0 - veil * 0.9);\n"
    "    OUTPUT = Finish(color, 1.0);\n"
    "}\n";

// --- Sprites: clouds, smoke, light beams -----------------------------------

static const char spriteVertex[] =
    "INPUT vec3 vertexPosition;\nINPUT vec2 vertexTexCoord;\nINPUT vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform float selfLit;\n"
    "VARYING vec3 worldPosition;\nVARYING vec2 uv;\nVARYING vec4 paint;\nVARYING vec4 haze;\n"
    "void main() {\n"                          // Sprites overlap many times, so the light is worked out per corner.
    "    worldPosition = vertexPosition;\n"
    "    uv = vertexTexCoord;\n"
    "    paint = vec4(vertexColor.rgb * vertexColor.rgb * (selfLit > 0.5 ? vec3(2.4) : skyLight * 0.8 + sunColor * 0.42), vertexColor.a);\n"
    "    haze = GetHaze(vertexPosition);\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char spriteFragment[] =
    "VARYING vec3 worldPosition;\nVARYING vec2 uv;\nVARYING vec4 paint;\nVARYING vec4 haze;\n"
    "uniform sampler2D texture0;\n"
    "uniform float nearFade;\n"
    "void main() {\n"
    "    vec4 texel = TEXTURE(texture0, uv);\n"
    "    float d = distance(worldPosition, cameraPosition);\n"
    "    float alpha = texel.a * paint.a * smoothstep(0.07 * nearFade, nearFade, d);\n"
    "    if (alpha < 0.004) discard;\n"
    "    OUTPUT = Finish(mix(paint.rgb * texel.rgb, haze.rgb, haze.a), alpha);\n"
    "}\n";

// --- Depth: writes the shadow map ------------------------------------------

static const char depthVertex[] =
    "INPUT vec3 vertexPosition;\nINPUT vec2 vertexTexCoord;\n"
    "uniform mat4 mvp;\n"
    "uniform float wither;\n"                // Only for trees: how much of them is still under the ground.
    "VARYING float depth;\n"
    "void main() { gl_Position = mvp * vec4(vertexPosition - vec3(0.0, vertexTexCoord.x * 32.0 * wither, 0.0), 1.0); depth = gl_Position.z * 0.5 + 0.5; }\n";

static const char depthFragment[] =
    "VARYING float depth;\n"
    "void main() {\n"
    "    vec4 v = fract(clamp(depth, 0.0, 0.99999) * vec4(1.0, 255.0, 65025.0, 16581375.0));\n"
    "    v -= v.yzww * vec4(1.0 / 255.0, 1.0 / 255.0, 1.0 / 255.0, 0.0);\n"
    "    OUTPUT = v;\n"
    "}\n";

// --- Screen: smooths edges when the 3D image is scaled to the display ------

static const char screenVertex[] =
    "INPUT vec3 vertexPosition;\nINPUT vec2 vertexTexCoord;\n"
    "uniform mat4 mvp;\n"
    "VARYING vec2 uv;\n"
    "void main() { uv = vertexTexCoord; gl_Position = mvp * vec4(vertexPosition, 1.0); }\n";

static const char screenFragment[] =
    "VARYING vec2 uv;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec2 texel;\n"
    "float Luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }\n"
    "void main() {\n"
    "    vec3 m = TEXTURE(texture0, uv).rgb;\n"
    "    float nw = Luma(TEXTURE(texture0, uv + vec2(-1.0, -1.0) * texel).rgb), ne = Luma(TEXTURE(texture0, uv + vec2(1.0, -1.0) * texel).rgb);\n"
    "    float sw = Luma(TEXTURE(texture0, uv + vec2(-1.0, 1.0) * texel).rgb), se = Luma(TEXTURE(texture0, uv + vec2(1.0, 1.0) * texel).rgb);\n"
    "    float lm = Luma(m), low = min(lm, min(min(nw, ne), min(sw, se))), high = max(lm, max(max(nw, ne), max(sw, se)));\n"
    "    if (high - low < 0.06) { OUTPUT = vec4(m, 1.0); return; }\n"
    "    vec2 dir = vec2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));\n"
    "    float reduce = max((nw + ne + sw + se) * 0.03125, 0.0078);\n"
    "    dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + reduce), -8.0, 8.0) * texel;\n"
    "    vec3 a = 0.5 * (TEXTURE(texture0, uv + dir * -0.1667).rgb + TEXTURE(texture0, uv + dir * 0.1667).rgb);\n"
    "    vec3 b = a * 0.5 + 0.25 * (TEXTURE(texture0, uv + dir * -0.5).rgb + TEXTURE(texture0, uv + dir * 0.5).rgb);\n"
    "    float lb = Luma(b);\n"
    "    OUTPUT = vec4((lb < low || lb > high) ? a : b, 1.0);\n"
    "}\n";

// --- Loading ---------------------------------------------------------------

// `airy` shaders work out the light or the haze at the corners.
typedef struct ShaderSource { const char *vertex, *fragment; bool common, shadows, airy; } ShaderSource;

static const ShaderSource sources[SHADER_COUNT] = {
    [SHADER_LIT] = { litVertex, litFragment, true, true, false },
    [SHADER_STAGE] = { litVertex, litFragment, true, true, false },
    [SHADER_TERRAIN] = { terrainVertex, terrainFragment, true, true, true },
    [SHADER_TREE] = { treeVertex, treeFragment, true, true, true },
    [SHADER_TREE_FADE] = { treeVertex, treeFragment, true, true, true },
    [SHADER_WATER] = { waterVertex, waterFragment, true, true, false },
    [SHADER_SKY] = { skyVertex, skyFragment, true, false, false },
    [SHADER_SPRITE] = { spriteVertex, spriteFragment, true, false, true },
    [SHADER_DEPTH] = { depthVertex, depthFragment, false, false, false },
    [SHADER_SCREEN] = { screenVertex, screenFragment, false, false, false },
};

static Shader shaders[SHADER_COUNT];

// Asking the driver for a location by name is slow, and every frame needs dozens.
typedef struct KnownUniform { const char *name; int location; } KnownUniform;
static KnownUniform knownUniforms[SHADER_COUNT][48];
static int knownCounts[SHADER_COUNT];

static int FindUniform(ShaderId id, const char *name) {
    KnownUniform *known = knownUniforms[id];
    for (int i = 0; i < knownCounts[id]; i++) if (known[i].name == name || strcmp(known[i].name, name) == 0) return known[i].location;
    int location = GetShaderLocation(shaders[id], name);
    if (knownCounts[id] < COUNT_OF(knownUniforms[id])) known[knownCounts[id]++] = (KnownUniform){ name, location };
    return location;
}

bool LoadGameShaders(int shadowTaps, bool detail) {
    static char vertex[4096], fragment[16384];
    static bool loadedBefore;       // Later the quality changes in the middle of a frame.
    bool ok = true;
    for (int i = 0; i < SHADER_COUNT; i++) {
        if (!loadedBefore) AnswerSystem();
        const ShaderSource *source = &sources[i];
        bool best = i == SHADER_STAGE;
        if (best && shadowTaps > 4 && detail) continue;     // The other one is already as good.
        snprintf(vertex, sizeof(vertex), "%s%s%s", VERTEX_HEADER, source->airy ? common : "", source->vertex);
        snprintf(fragment, sizeof(fragment), "%s#define SHADOW_TAPS %d\n%s%s%s%s%s", FRAGMENT_HEADER, best ? 9 : shadowTaps, detail || best ? "#define DETAIL\n" : "", i == SHADER_TREE_FADE ? "#define FADE\n" : "",
                 source->common ? common : "", source->shadows ? shadows : "", source->fragment);
        shaders[i] = LoadShaderFromMemory(vertex, fragment);
        if (!IsShaderValid(shaders[i])) { ok = false; continue; }
        shaders[i].locs[SHADER_LOC_MAP_ALBEDO] = GetShaderLocation(shaders[i], source->shadows || i == SHADER_SKY ? "noiseMap" : "texture0");
        shaders[i].locs[SHADER_LOC_MAP_METALNESS] = GetShaderLocation(shaders[i], "depthMap");
        shaders[i].locs[SHADER_LOC_MAP_ROUGHNESS] = GetShaderLocation(shaders[i], "shadowMap");
        shaders[i].locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(shaders[i], "matModel");
    }
    loadedBefore = true;
    return ok;
}

void UnloadGameShaders(void) {
    for (int i = 0; i < SHADER_COUNT; i++) {
        if (shaders[i].id != 0) UnloadShader(shaders[i]);
        shaders[i] = (Shader){ 0 };
        knownCounts[i] = 0;
    }
}

Shader GetGameShader(ShaderId id) { return shaders[id]; }

static void SetUniform(ShaderId id, const char *name, const void *value, int type) {
    if (shaders[id].id == 0) return;
    int location = FindUniform(id, name);
    if (location >= 0) SetShaderValue(shaders[id], location, value, type);
}

void SetUniformFloat(ShaderId id, const char *name, float value) { SetUniform(id, name, &value, SHADER_UNIFORM_FLOAT); }
void SetUniformVec2(ShaderId id, const char *name, Vector2 value) { SetUniform(id, name, &value, SHADER_UNIFORM_VEC2); }
void SetUniformVec3(ShaderId id, const char *name, Vector3 value) { SetUniform(id, name, &value, SHADER_UNIFORM_VEC3); }

void SetAtmosphere(const Atmosphere *atmosphere) {
    for (int i = 0; i < SHADER_COUNT; i++) {
        if (!sources[i].common || shaders[i].id == 0) continue;
        ShaderId id = (ShaderId)i;
        SetUniformVec3(id, "sunDirection", atmosphere->sunDirection);
        SetUniformVec3(id, "sunColor", atmosphere->sunColor);
        SetUniformVec3(id, "skyLight", atmosphere->skyLight);
        SetUniformVec3(id, "groundLight", atmosphere->groundLight);
        SetUniformVec3(id, "zenithColor", atmosphere->zenithColor);
        SetUniformVec3(id, "horizonColor", atmosphere->horizonColor);
        SetUniformFloat(id, "visibility", atmosphere->visibility);
        SetUniformFloat(id, "exposure", atmosphere->exposure);
        SetUniformFloat(id, "lamps", atmosphere->lamps);
        SetUniformFloat(id, "deep", atmosphere->depth);
    }
    SetUniformFloat(SHADER_SKY, "cloudCover", atmosphere->cloudCover);
    SetUniformFloat(SHADER_SKY, "stars", atmosphere->stars);
    SetUniformFloat(SHADER_SKY, "moon", atmosphere->moon);
}

void SetFrameUniforms(const FrameUniforms *frame) {
    for (int i = 0; i < SHADER_COUNT; i++) {
        if (!sources[i].common || shaders[i].id == 0) continue;
        ShaderId id = (ShaderId)i;
        SetUniformVec3(id, "cameraPosition", frame->cameraPosition);
        SetUniformFloat(id, "time", frame->time);
        if (!sources[i].shadows) continue;
        SetUniformFloat(id, "shadowTexel", frame->shadowTexel);
        SetUniformFloat(id, "shadowMode", frame->shadowMode);
        SetUniform(id, "blob", &frame->blob, SHADER_UNIFORM_VEC4);
        int location = FindUniform(id, "shadowMatrix");
        if (location >= 0) SetShaderValueMatrix(shaders[i], location, frame->shadowMatrix);
    }
}
