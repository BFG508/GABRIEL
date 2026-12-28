// What the files with the pieces of the aircraft share. The rules of a KitDef
// use these names.
#ifndef KIT_RULES_H
#define KIT_RULES_H

#include "kit.h"
#include "machinery.h"

#define ANY 0.0f, 999.0f, -999.0f, 999.0f, -999.0f, 999.0f
#define KIND(name) (1U << SHAPE_##name)
#define HULL(number) (1U << (SHAPE_HULL + (number)))       // The first hull of the model is 0.

void AddSeats(MeshBuilder *b, const ShapeLog *log, Color color, SeatKind kind);
void Place(MeshBuilder *b, float x, float y, float z, float scale);      // Where the next machine goes.

extern const KitDef typhoonKit, tomcatKit, berkutKit, b2Kit, falconKit, concordeKit, tu144Kit;     // kit_jets.c
extern const KitDef jumboKit, belugaKit, mriyaKit;                                             // kit_giants.c
extern const KitDef fokkerKit, mi26Kit, hindenburgKit;                                         // kit_classics.c

#endif
