#ifndef PHYSICS_H
#define PHYSICS_H

#include <stdbool.h>

#define BALL_RADIUS 7.0f

typedef struct { float x, y; } Vec2;

typedef struct { Vec2 pos, vel; } Ball;

typedef struct {
	Vec2 pivot;
	float side;  // 1 points right (left flipper), -1 points left
	float angle; // positive droops below horizontal
	float omega;
} Flipper;

#define FLIPPER_LENGTH 46.0f
#define FLIPPER_BASE_RADIUS 7.0f
#define FLIPPER_TIP_RADIUS 4.0f
#define FLIPPER_REST 0.44f
#define FLIPPER_UP -0.52f

// Collision functions return the impact speed, or 0 if there was no impact.
float collideSegment(Ball* ball, Vec2 a, Vec2 b, float radius, float bounce, float kick);
float collideOneWay(Ball* ball, Vec2 a, Vec2 b, float bounce);
float collideInsideArch(Ball* ball, Vec2 center, float radius, float bounce);
float collideFlipper(Ball* ball, const Flipper* flipper);

Vec2 flipperTip(const Flipper* flipper);
void updateFlipper(Flipper* flipper, bool pressed, float dt);

#endif
