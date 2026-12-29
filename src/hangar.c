#include "hangar.h"

#include <math.h>
#include <stddef.h>

#include "audio.h"
#include "canvas.h"
#include "kit.h"
#include "render.h"
#include "widgets.h"
#include "worker.h"

#define LENS 42.0f                  // Degrees, before any zoom.
#define STAGE_DISTANCE 17.5f        // The world grows or shrinks, and the camera always stays this far away.
#define APART_SECONDS 2.8f
#define CLICK_REACH 8.0f            // A longer movement turns the aircraft instead of choosing a piece.
#define MAX_ZOOM 9.0f

typedef enum HangarView { VIEW_WHOLE, VIEW_APART, VIEW_PIECE } HangarView;

static Kit kits[2], *shown = &kits[0], *next = &kits[1];
static AircraftId wanted, workingOn;
static bool working;
static HangarView view;
static int chosen, hovered = -1;            // Pieces.
static int listChanges;                     // The focus of the list must move somewhere else.
static float apart;                         // 0..1, how far the work has come.
static float light[MAX_KIT_PIECES * 2], alpha[MAX_KIT_PIECES * 2];
static float listScroll, side, panelHeight = 170.0f;    // `side`: the aircraft leaves the stage by one side and enters by the other.
static bool still;                          // The player prefers less movement.
static float frameTime, idleTime, pickTimer;

// The camera, in meters around the aircraft.
static float yaw, pitch, zoom, distance;
static Vector3 target;
static Vector2 pan;                         // Of the image, in virtual units.
static bool settled, turning, facing;        // `facing`: it turns to the side that shows more.
static Vector2 pressPoint, lastPointer;
static Camera3D camera;
static Vector2 shift;                       // Of the image, in halves of the screen.
static Matrix standing;                     // From the aircraft to the stage.

static const KitDef *GetShownDef(void) { return GetKitDef(shown->id); }
static bool IsChosenPart(int part) { return shown->parts[part].piece == chosen && shown->parts[part].side >= 0.0f; }

// --- Aircraft on the stage -------------------------------------------------

static void BuildNext(void) { BuildKit(next, workingOn); }

static void ResetView(void) {
    zoom = 1.0f;
    pan = (Vector2){ 0 };
}

static void ShowNext(void) {
    Kit *old = shown;
    shown = next;
    next = old;
    FreeKit(next);
    SendKit(shown);
    apart = 0.0f;
    hovered = -1;
    chosen = 0;
    for (int i = 0; i < COUNT_OF(light); i++) light[i] = alpha[i] = 1.0f;
}

static void UpdateStageAircraft(void) {
    bool empty = shown->partCount == 0;
    if (!working && (empty || shown->id != wanted)) {
        workingOn = wanted;
        working = true;
        StartWork(BuildNext);
    }
    if (!working) { side = still ? 0.0f : Damp(side, 0.0f, 12.0f, frameTime); return; }
    float way = !empty && wanted < shown->id ? 1.0f : -1.0f;
    side = empty || still ? way : Approach(side, way, frameTime / 0.10f);
    HelpWork(0.008f);
    if (side != way || !IsWorkDone()) return;
    FinishWork();
    working = false;
    ShowNext();
    side = empty || still ? 0.0f : -way;
    settled = false;
}

void OpenHangar(AircraftId first) {
    wanted = first;
    view = VIEW_WHOLE;
    listScroll = 0.0f;
    yaw = 2.35f;            // From the front.
    pitch = 0.26f;
    facing = false;
    idleTime = 100.0f;
    settled = turning = false;
    ResetView();
    UpdateStageAircraft();
}

void CloseHangar(void) {
    if (working) FinishWork();
    working = false;
    FreeKit(&kits[0]);
    FreeKit(&kits[1]);
}

static float GetBestSide(void) { return view == VIEW_PIECE && GetShownDef()->pieces[chosen].side == SIDE_BACK ? 0.70f : 2.35f; }

// Flat pieces show more from above.
static float GetBestHeight(void) {
    for (int i = 0; i < shown->partCount && view == VIEW_PIECE && GetShownDef()->pieces[chosen].side != SIDE_LEVEL; i++) {
        Vector3 half = shown->parts[i].half;
        if (IsChosenPart(i) && half.y < 0.22f * fmaxf(half.x, half.z) && half.x > 0.3f * half.z) return 0.72f;
    }
    return 0.26f;
}

static void ChooseView(HangarView to, int piece) {
    if (view != to || chosen != piece) ResetView();
    if ((view == VIEW_WHOLE) != (to == VIEW_WHOLE)) { listScroll = 0.0f; listChanges++; }
    view = to;
    chosen = piece;
    hovered = -1;
    pickTimer = 0.0f;
    facing = to != VIEW_WHOLE;
    idleTime = 0.0f;
}

bool StepBackInHangar(void) {
    if (view == VIEW_WHOLE) return false;
    int piece = chosen;
    ChooseView(view == VIEW_PIECE ? VIEW_APART : VIEW_WHOLE, chosen);
    chosen = piece;
    return true;
}

int GetHangarList(void) { return listChanges; }
int GetHangarFocus(void) { return view == VIEW_WHOLE ? (int)wanted + 1 : chosen + 1; }
const char *GetHangarTitle(void) { return view == VIEW_WHOLE || shown->partCount == 0 ? "Hangar" : GetAircraft(shown->id)->name; }

// --- Camera ----------------------------------------------------------------

static Rectangle GetFreeArea(void) {
    Rectangle area = GetCanvasArea();
    return (Rectangle){ area.x + 268.0f, area.y + 64.0f, area.width - 280.0f, area.height - 64.0f - panelHeight - 28.0f };
}

static Vector3 GetPartCorner(const KitPart *part, int number) {
    Vector3 half = part->half;
    return Vector3Add(part->center, (Vector3){ number % 2 == 0 ? half.x : -half.x, number / 2 % 2 == 0 ? half.y : -half.y, number / 4 == 0 ? half.z : -half.z });
}

// Rests on its wheels when it is whole, and rises to make room for its pieces.
static Matrix GetStanding(void) {
    const Vector3 *wheels = shown->wheels;
    float lowest = fminf(wheels[0].y, wheels[1].y), together = 1.0f - SmoothStep(0.0f, 1.0f, apart);
    float lean = atan2f(wheels[0].y - wheels[1].y, fabsf(wheels[0].z - wheels[1].z)) * (wheels[0].z > 0.0f ? 1.0f : -1.0f) * together;
    Matrix rest = MatrixRotateX(lean);
    if (fabsf(lean) > 0.0001f) lowest = fminf(Vector3Transform(wheels[0], rest).y, Vector3Transform(wheels[1], rest).y);
    float size = Vector3Distance(shown->whole.min, shown->whole.max), raised = fmaxf(size * 0.05f - shown->apart.min.y, -lowest);
    return MatrixMultiply(rest, MatrixTranslate(0.0f, Lerp(raised, -lowest, together), 0.0f));
}

static void MoveCamera(void) {
    Matrix rest = GetStanding();
    Vector2 size = GetCanvasSize();
    Rectangle room = GetFreeArea();
    Vector3 out = { cosf(pitch) * sinf(yaw), sinf(pitch), cosf(pitch) * cosf(yaw) }, right = { cosf(yaw), 0.0f, -sinf(yaw) }, up = Vector3CrossProduct(out, right);
    float lens = tanf(LENS * 0.5f * DEG2RAD);
    Vector3 low = { 1.0e6f, 1.0e6f, 1.0e6f }, high = { -1.0e6f, -1.0e6f, -1.0e6f };      // Across the image, up, and toward the camera.
    for (int i = 0; i < shown->partCount; i++) {
        if (view == VIEW_PIECE && !IsChosenPart(i)) continue;
        Matrix place = MatrixMultiply(GetPartTransform(shown, i, view == VIEW_WHOLE ? 0.0f : 1.0f), rest);
        for (int k = 0; k < 8; k++) {
            Vector3 corner = Vector3Transform(GetPartCorner(&shown->parts[i], k), place);
            Vector3 seen = { Vector3DotProduct(corner, right), Vector3DotProduct(corner, up), Vector3DotProduct(corner, out) };
            low = Vector3Min(low, seen);
            high = Vector3Max(high, seen);
        }
    }
    if (shown->partCount == 0) { low = (Vector3){ -5.0f, -2.0f, -5.0f }; high = (Vector3){ 5.0f, 3.0f, 5.0f }; }      // Until the first aircraft arrives.
    Vector3 box = Vector3Subtract(high, low), center = Vector3Lerp(low, high, 0.5f);
    Vector3 middle = Vector3Add(Vector3Scale(right, center.x), Vector3Add(Vector3Scale(up, center.y), Vector3Scale(out, center.z)));
    // As near as it fits in the free part of the screen. What comes forward looks larger.
    float wantedDistance = fmaxf(box.x / room.width, box.y / room.height) * 0.5f * size.y / lens;
    for (int i = 0; i < shown->partCount; i++) {
        if (view == VIEW_PIECE && !IsChosenPart(i)) continue;
        Matrix place = MatrixMultiply(GetPartTransform(shown, i, view == VIEW_WHOLE ? 0.0f : 1.0f), rest);
        for (int k = 0; k < 8; k++) {
            Vector3 corner = Vector3Subtract(Vector3Transform(GetPartCorner(&shown->parts[i], k), place), middle);
            float x = fabsf(Vector3DotProduct(corner, right)) / room.width, y = fabsf(Vector3DotProduct(corner, up)) / room.height;
            wantedDistance = fmaxf(wantedDistance, fmaxf(x, y) * 1.05f * size.y / lens + Vector3DotProduct(corner, out));
        }
    }
    if (!settled || still) {
        distance = wantedDistance;
        target = middle;
        settled = true;
    }
    float speed = view == VIEW_WHOLE ? 3.2f : 4.5f;
    distance = Damp(distance, wantedDistance, speed, frameTime);
    target = DampV(target, middle, speed, frameTime);

    float scale = STAGE_DISTANCE / distance;
    // The stage turns, like a plate, and the camera only climbs. The light always comes from its side.
    standing = MatrixMultiply(MatrixMultiply(rest, MatrixScale(scale, scale, scale)), MatrixRotateY(-yaw));
    Vector3 at = Vector3Transform(Vector3Scale(target, scale), MatrixRotateY(-yaw)), above = { 0.0f, sinf(pitch), cosf(pitch) };
    camera = (Camera3D){ .position = Vector3Add(at, Vector3Scale(above, STAGE_DISTANCE)), .target = at, .up = { 0.0f, cosf(pitch), -sinf(pitch) }, .fovy = 2.0f * atanf(lens / zoom) * RAD2DEG, .projection = CAMERA_PERSPECTIVE };
    // The aircraft appears in the free part of the screen.
    shift = (Vector2){ (room.x + room.width * 0.5f + pan.x + side * size.x * 0.75f) * 2.0f / size.x - 1.0f, 1.0f - (room.y + room.height * 0.5f + pan.y) * 2.0f / size.y };
}

static void GetCameraAxes(Vector3 *forward, Vector3 *right) {
    *forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    *right = Vector3Normalize(Vector3CrossProduct(*forward, camera.up));
}

static Ray GetPointerRay(Vector2 pointer) {
    Vector2 size = GetCanvasSize();
    float sharp = tanf(camera.fovy * 0.5f * DEG2RAD), x = pointer.x * 2.0f / size.x - 1.0f - shift.x, y = 1.0f - pointer.y * 2.0f / size.y - shift.y;
    Vector3 forward, right;
    GetCameraAxes(&forward, &right);
    Vector3 way = Vector3Add(forward, Vector3Add(Vector3Scale(right, x * sharp * size.x / size.y), Vector3Scale(camera.up, y * sharp)));
    Matrix back = MatrixInvert(standing);
    Vector3 from = Vector3Transform(camera.position, back), to = Vector3Transform(Vector3Add(camera.position, way), back);
    return (Ray){ from, Vector3Normalize(Vector3Subtract(to, from)) };
}

static Vector2 GetSpot(Vector3 point) {
    Vector2 size = GetCanvasSize();
    Vector3 forward, right;
    GetCameraAxes(&forward, &right);
    Vector3 away = Vector3Subtract(Vector3Transform(point, standing), camera.position);
    float scale = size.y * 0.5f / (fmaxf(Vector3DotProduct(away, forward), 0.1f) * tanf(camera.fovy * 0.5f * DEG2RAD));
    return (Vector2){ size.x * 0.5f * (1.0f + shift.x) + Vector3DotProduct(away, right) * scale, size.y * 0.5f * (1.0f - shift.y) - Vector3DotProduct(away, camera.up) * scale };
}

// The piece under the pointer, or the nearest one if none is: a finger is wider than a gun.
static int FindPiece(Vector2 pointer) {
    int part = FindKitPart(shown, GetPointerRay(pointer), 1.0f);
    float nearest = GetInputDevice() == DEVICE_TOUCH ? 44.0f : 24.0f;
    for (int i = 0, straight = part; i < shown->partCount && straight < 0; i++) {
        float away = Vector2Distance(GetSpot(Vector3Transform(shown->parts[i].center, GetPartTransform(shown, i, 1.0f))), pointer);
        if (away >= nearest) continue;
        nearest = away;
        part = i;
    }
    return part >= 0 ? shown->parts[part].piece : -1;
}

// --- Hands -----------------------------------------------------------------

static void ZoomBy(float amount, Vector2 around) {
    float before = zoom;
    zoom = ClampF(zoom * expf(amount), 0.6f, MAX_ZOOM);
    // What is under the pointer stays there.
    Rectangle room = GetFreeArea();
    Vector2 from = { around.x - room.x - room.width * 0.5f, around.y - room.y - room.height * 0.5f };
    float grown = zoom / before, reach = fmaxf(zoom - 1.0f, 0.0f);
    pan = Vector2Add(Vector2Scale(Vector2Subtract(pan, from), grown), from);
    pan.x = ClampF(pan.x, -room.width * 0.5f * reach, room.width * 0.5f * reach);
    pan.y = ClampF(pan.y, -room.height * 0.5f * reach, room.height * 0.5f * reach);
}

static void UpdateHands(const MenuInput *input) {
    Rectangle room = GetFreeArea();
    bool inside = CheckCollisionPointRec(input->pointer, room);
    Vector2 middle = { room.x + room.width * 0.5f, room.y + room.height * 0.5f };
    idleTime += frameTime;
    if (input->pressed) {
        turning = inside;
        pressPoint = lastPointer = input->pointer;
    }
    bool moved = Vector2Distance(pressPoint, input->pointer) > CLICK_REACH;
    if (turning && input->down && !input->pinching) {
        Vector2 way = Vector2Subtract(input->pointer, lastPointer);
        yaw -= way.x * 0.0075f / fmaxf(zoom * 0.7f, 1.0f);
        pitch += way.y * 0.0060f / fmaxf(zoom * 0.7f, 1.0f);
        idleTime = 0.0f;
    }
    lastPointer = input->pointer;
    yaw += input->turn.x * 1.9f * frameTime;
    pitch -= input->turn.y * 1.4f * frameTime;
    if (Vector2Length(input->turn) > 0.05f || input->zoom != 0.0f) idleTime = 0.0f;
    pitch = ClampF(pitch, -1.45f, 1.50f);
    if (input->pinching) { idleTime = 0.0f; pressPoint = (Vector2){ -1000.0f, -1000.0f }; }      // Lifting the fingers chooses nothing.
    if (input->zoom != 0.0f) ZoomBy(input->zoom, input->pinching ? input->pointer : middle);
    if (inside && input->wheel != 0.0f) { ZoomBy(input->wheel * 0.16f, input->pointer); idleTime = 0.0f; }
    if (idleTime <= 0.0f) facing = false;
    if (facing) {
        float away = remainderf(GetBestSide() - yaw, 2.0f * PI);
        yaw += away * (still ? 1.0f : 1.0f - expf(-5.0f * frameTime));
        pitch = still ? GetBestHeight() : Damp(pitch, GetBestHeight(), 5.0f, frameTime);
        if (fabsf(away) < 0.01f) facing = false;
    }
    // It turns by itself until somebody touches it, except while there is a piece to choose.
    if (!still && view != VIEW_APART && idleTime > 5.0f) yaw += 0.22f * frameTime * Saturate(idleTime - 5.0f);

    if (view != VIEW_APART) { hovered = -1; return; }
    if (apart < 0.92f || shown->partCount == 0) return;
    bool click = turning && input->released && inside && !moved;
    pickTimer -= frameTime;
    if (input->pointerVisible && inside && !input->down && pickTimer <= 0.0f) {
        int found = FindPiece(input->pointer);
        if (found != hovered && found >= 0) PlaySoundEffect(SOUND_MOVE);
        hovered = found;
        pickTimer = 0.04f;
    }
    if (click) {
        int piece = FindPiece(input->pointer);
        if (piece >= 0) { PlaySoundEffect(SOUND_CONFIRM); ChooseView(VIEW_PIECE, piece); listChanges++; }
    }
}

// --- Drawing ---------------------------------------------------------------

static void UpdatePieces(void) {
    const KitDef *def = GetShownDef();
    float before = apart, goal = view == VIEW_WHOLE ? 0.0f : 1.0f;
    apart = still ? goal : Approach(apart, goal, frameTime / APART_SECONDS);
    // Each piece sounds when it comes loose, or when it falls into place.
    for (int i = 0; i < def->pieceCount && !still; i++) if ((GetPieceProgress(def, i, before) > 0.02f) != (GetPieceProgress(def, i, apart) > 0.02f)) { PlaySoundEffect(SOUND_SWITCH); break; }
    for (int i = 0; i < shown->partCount; i++) {
        bool lit = view != VIEW_APART || hovered < 0 || shown->parts[i].piece == hovered;
        light[i] = still ? (lit ? 1.0f : 0.45f) : Damp(light[i], lit ? 1.0f : 0.45f, 16.0f, frameTime);
        bool seen = view != VIEW_PIECE || IsChosenPart(i);
        alpha[i] = still ? (seen ? 1.0f : 0.0f) : Approach(alpha[i], seen ? 1.0f : 0.0f, frameTime / 0.28f);
    }
}

static void DrawPieceLabel(void) {
    if (view != VIEW_APART || hovered < 0 || apart < 0.92f) return;
    int part = -1;
    for (int i = 0; i < shown->partCount && part < 0; i++) if (shown->parts[i].piece == hovered) part = i;
    if (part < 0) return;
    const PieceDef *piece = &GetShownDef()->pieces[hovered];
    Rectangle room = GetFreeArea();
    Matrix place = GetPartTransform(shown, part, 1.0f);
    Vector2 spot = GetSpot(Vector3Transform(shown->parts[part].center, place));
    float top = spot.y;
    for (int k = 0; k < 8; k++) top = fminf(top, GetSpot(Vector3Transform(GetPartCorner(&shown->parts[part], k), place)).y);
    float width = fmaxf(MeasureLabel(piece->name, 19.0f, WEIGHT_BOLD), MeasureLabel(GetPieceNote(piece), 15.0f, WEIGHT_REGULAR)) + 28.0f;
    Rectangle box = { spot.x + 46.0f, top - 74.0f, width, 56.0f };
    if (box.x + box.width > room.x + room.width) box.x = spot.x - 46.0f - box.width;
    box.x = ClampF(box.x, room.x, fmaxf(room.x + room.width - box.width, room.x));
    box.y = ClampF(box.y, room.y + 4.0f, fmaxf(room.y + room.height - box.height, room.y + 4.0f));
    Vector2 corner = { ClampF(spot.x, box.x + 12.0f, box.x + box.width - 12.0f), box.y + box.height };
    if (spot.y > corner.y + 4.0f) DrawStroke(spot, corner, 2.0f, COLOR_IVORY);
    FillDot(spot, 4.5f, COLOR_IVORY);
    FillRound(box, 10.0f, WithAlpha(COLOR_INK, 0.92f));
    DrawLabel(piece->name, box.x + 14.0f, box.y + 8.0f, 19.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(GetPieceNote(piece), box.x + 14.0f, box.y + 32.0f, 15.0f, COLOR_MUTED, WEIGHT_REGULAR, ALIGN_LEFT);
}

void UpdateHangar(const MenuInput *input, bool reduceMotion, float dt) {
    frameTime = dt;
    still = reduceMotion;
    UpdateStageAircraft();
    StageItem items[MAX_KIT_PIECES * 2];
    int count = shown->partCount;
    if (count > 0) {
        UpdateHands(input);
        UpdatePieces();
    }
    MoveCamera();
    for (int i = 0; i < count; i++) {
        const KitPart *part = &shown->parts[i];
        items[i] = (StageItem){ part->mesh, part->glass, MatrixMultiply(GetPartTransform(shown, i, apart), standing), light[i], alpha[i], GetShownDef()->pieces[part->piece].metal ? (Color){ 104, 98, 94, 255 } : GetShownDef()->lining };
    }
    float size = Vector3Distance(shown->whole.min, shown->whole.max);
    Stage stage = { .camera = camera, .shift = shift, .floorScale = count > 0 ? ClampF(size * STAGE_DISTANCE / distance / 16.0f, 0.7f, 6.0f) : 1.0f, .panel = GetPanelSize(shown->id) };
    RenderStage(&stage, items, count);
    DrawPieceLabel();
    static const char *const hints[] = { [DEVICE_KEYBOARD] = "WASD to Turn, Q and E to Zoom", [DEVICE_GAMEPAD] = "Right Stick to Turn, Triggers to Zoom", [DEVICE_TOUCH] = "Drag to Turn, Pinch to Zoom" };
    Rectangle area = GetCanvasArea();
    const char *hint = GetInputDevice() == DEVICE_KEYBOARD && input->pointerVisible ? "Drag to Turn, Scroll to Zoom" : hints[GetInputDevice()];
    DrawLabel(hint, area.x + area.width - 24.0f, area.y + 26.0f, 16.0f, WithAlpha(COLOR_MUTED, 1.0f - Saturate((zoom - 1.0f) * 3.0f)), WEIGHT_REGULAR, ALIGN_RIGHT);     // Not over what has come near.
}

// The list of aircraft, also in the screen where the player chooses one. Every family has its name above it.
#define FAMILY_HEADING 26.0f

float GetAircraftListHeight(float step) { return step * (float)AIRCRAFT_COUNT + FAMILY_HEADING * (float)FAMILY_COUNT; }

Rectangle PlaceAircraftRow(Rectangle list, float top, float step, int index) {
    AircraftFamily family = GetAircraft((AircraftId)index)->family;
    Rectangle row = { list.x, top + step * (float)index + FAMILY_HEADING * (float)(family + 1), list.width, step };
    if (index == 0 || GetAircraft((AircraftId)(index - 1))->family != family) DrawLabel(GetFamilyName(family), row.x + 16.0f, row.y - 18.0f, 13.0f, COLOR_ACCENT, WEIGHT_BOLD, ALIGN_LEFT);
    return row;
}

void DrawHangarList(bool ready) {
    Rectangle area = GetCanvasArea();
    bool whole = view == VIEW_WHOLE;
    const KitDef *def = GetShownDef();
    int count = whole ? AIRCRAFT_COUNT : def->pieceCount;
    Rectangle list = { area.x + 20.0f, area.y + 72.0f, 236.0f, area.height - 92.0f };
    float step = whole ? Clamp(list.height / (float)count, GetRowHeight(), 76.0f) : Clamp(list.height / (float)count, GetRowHeight() * 0.86f, 52.0f);
    float length = whole ? GetAircraftListHeight(step) : step * (float)count;
    list.height = fminf(list.height, length);
    DrawPanel(list, 0.86f);
    float top = list.y + BeginScroll(list, length, &listScroll);
    int pointed = -1;
    for (int i = 0; i < count; i++) {
        Rectangle r = whole ? PlaceAircraftRow(list, top, step, i) : (Rectangle){ list.x, top + step * (float)i, list.width, step };
        WidgetState state = TouchArea(r, true, false);
        bool marked = whole ? i == (int)wanted : view == VIEW_PIECE && i == chosen;
        if (state.clicked) PlaySoundEffect(SOUND_CONFIRM);
        if (whole) {
            if ((state.clicked || (state.reached && ready)) && !working) wanted = (AircraftId)i;
        } else {
            if (state.clicked || (state.reached && ready && view == VIEW_PIECE && !marked)) ChooseView(VIEW_PIECE, i);
            else if (state.focused && GetInputDevice() != DEVICE_TOUCH && (state.reached || state.glow > 0.6f)) pointed = i;
        }
        float lit = marked ? 1.0f : state.glow * 0.30f;
        if (lit > 0.02f) FillRound((Rectangle){ r.x + 4.0f, r.y + 2.0f, r.width - 8.0f, r.height - 4.0f }, 12.0f, WithAlpha(COLOR_IVORY, lit));
        Color text = marked ? COLOR_INK : COLOR_IVORY;
        if (whole) {
            const AircraftSpec *spec = GetAircraft((AircraftId)i);
            DrawLabel(spec->name, r.x + 16.0f, r.y + r.height * 0.5f - 18.0f, 18.0f, text, WEIGHT_BOLD, ALIGN_LEFT);
            DrawLabel(spec->role, r.x + 16.0f, r.y + r.height * 0.5f + 2.0f, 13.0f, WithAlpha(text, 0.78f), WEIGHT_REGULAR, ALIGN_LEFT);
        } else {
            DrawLabel(def->pieces[i].name, r.x + 16.0f, r.y + (r.height - 17.0f) * 0.5f, 17.0f, text, WEIGHT_BOLD, ALIGN_LEFT);
        }
    }
    EndScroll();
    // The row under the pointer also shows its piece on the stage.
    bool outside = !CheckCollisionPointRec(lastPointer, GetFreeArea());
    if (view == VIEW_APART && outside) hovered = pointed;
}

void DrawHangarPanel(void) {
    if (shown->partCount == 0) return;
    Rectangle area = GetCanvasArea();
    const KitDef *def = GetShownDef();
    const PieceDef *piece = view == VIEW_PIECE ? &def->pieces[chosen] : NULL;
    const char *name = piece != NULL ? piece->name : GetAircraft(shown->id)->name, *story = piece != NULL ? GetPieceStory(piece) : def->story;
    const float button = 176.0f, high = GetRowHeight() > 50.0f ? 52.0f : 44.0f;
    float width = area.width - 294.0f, words = width - button - 66.0f;
    float needed = fmaxf(78.0f + DrawParagraph(story, 0.0f, 0.0f, words, 16.0f, BLANK, ALIGN_LEFT) + 18.0f, high * 2.0f + 50.0f);
    panelHeight = !settled || still ? needed : Damp(panelHeight, needed, 18.0f, frameTime);
    Rectangle panel = { area.x + 274.0f, area.y + area.height - 20.0f - panelHeight, width, panelHeight };
    DrawPanel(panel, 0.86f);
    float x = panel.x + 22.0f;
    DrawLabel(name, x, panel.y + 14.0f, 27.0f, COLOR_IVORY, WEIGHT_BOLD, ALIGN_LEFT);
    DrawLabel(piece != NULL ? GetPieceNote(piece) : TextFormat("%s, First Flight in %s", def->maker, def->firstFlight), x, panel.y + 48.0f, 16.0f, COLOR_ACCENT, WEIGHT_REGULAR, ALIGN_LEFT);
    DrawParagraph(story, x, panel.y + 76.0f, words, 16.0f, MixColor(COLOR_MUTED, COLOR_IVORY, 0.55f), ALIGN_LEFT);
    Rectangle r = { panel.x + panel.width - 20.0f - button, panel.y + 20.0f, button, high };
    if (view == VIEW_WHOLE) {
        if (Button(r, "Take Apart", BUTTON_PRIMARY, !working)) ChooseView(VIEW_APART, 0);
        return;
    }
    if (view == VIEW_PIECE) {
        if (Button(r, "All Pieces", BUTTON_NORMAL, true)) ChooseView(VIEW_APART, chosen);
        r.y += high + 10.0f;
    }
    if (Button(r, "Put Together", view == VIEW_APART ? BUTTON_NORMAL : BUTTON_QUIET, true)) ChooseView(VIEW_WHOLE, 0);
}

#if defined(GABRIEL_TOOLS)
void PoseHangar(AircraftId id, bool taken, int piece) {
    OpenHangar(id);
    while (working) {
        UpdateStageAircraft();
        WaitTime(0.002);
    }
    piece = (int)fminf((float)piece, (float)(GetShownDef()->pieceCount - 1));
    listChanges++;
    if (taken) ChooseView(piece < 0 ? VIEW_APART : VIEW_PIECE, piece < 0 ? 0 : piece);
    apart = taken ? 1.0f : 0.0f;
    for (int i = 0; i < shown->partCount; i++) alpha[i] = view != VIEW_PIECE || IsChosenPart(i) ? 1.0f : 0.0f;
    settled = facing = false;
    yaw = GetBestSide();
    pitch = GetBestHeight();
}
#endif
