#include "physics.h"

#include <math.h>

#define FLIPPER_RAISE_SPEED 18.0f
#define FLIPPER_DROP_SPEED 10.0f
#define FLIPPER_BOUNCE 0.35f

static float closestOnSegment(Vec2 p, Vec2 a, Vec2 b)
{
	float dx = b.x - a.x, dy = b.y - a.y;
	float lengthSq = dx * dx + dy * dy;
	if (lengthSq < 0.0001f)
		return 0.0f;
	float t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / lengthSq;
	return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

static float resolve(Ball* ball, Vec2 contact, float radius, Vec2 surfaceVel, float bounce, float kick)
{
	float nx = ball->pos.x - contact.x, ny = ball->pos.y - contact.y;
	float reach = radius + BALL_RADIUS;
	float distSq = nx * nx + ny * ny;
	if (distSq >= reach * reach)
		return 0.0f;

	float dist = sqrtf(distSq);
	if (dist < 0.001f) {
		nx = 0.0f;
		ny = -1.0f;
	} else {
		nx /= dist;
		ny /= dist;
	}
	ball->pos.x = contact.x + nx * reach;
	ball->pos.y = contact.y + ny * reach;

	float vn = (ball->vel.x - surfaceVel.x) * nx + (ball->vel.y - surfaceVel.y) * ny;
	if (vn >= 0.0f)
		return 0.0f;
	float out = -vn * bounce;
	if (out < kick)
		out = kick;
	ball->vel.x += (out - vn) * nx;
	ball->vel.y += (out - vn) * ny;
	return -vn;
}

float collideSegment(Ball* ball, Vec2 a, Vec2 b, float radius, float bounce, float kick)
{
	float t = closestOnSegment(ball->pos, a, b);
	Vec2 contact = { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
	return resolve(ball, contact, radius, (Vec2){ 0.0f, 0.0f }, bounce, kick);
}

float collideOneWay(Ball* ball, Vec2 a, Vec2 b, float bounce)
{
	// Solid only on the left-hand side of a->b, as seen on screen.
	float nx = b.y - a.y, ny = a.x - b.x;
	float side = (ball->pos.x - a.x) * nx + (ball->pos.y - a.y) * ny;
	float approach = ball->vel.x * nx + ball->vel.y * ny;
	if (side <= 0.0f || approach >= 0.0f)
		return 0.0f;
	return collideSegment(ball, a, b, 1.0f, bounce, 0.0f);
}

float collideInsideArch(Ball* ball, Vec2 center, float radius, float bounce)
{
	float dx = ball->pos.x - center.x, dy = ball->pos.y - center.y;
	float limit = radius - BALL_RADIUS;
	float distSq = dx * dx + dy * dy;
	if (dy > 0.0f || distSq <= limit * limit)
		return 0.0f;

	float dist = sqrtf(distSq);
	dx /= dist;
	dy /= dist;
	ball->pos.x = center.x + dx * limit;
	ball->pos.y = center.y + dy * limit;
	float vn = ball->vel.x * dx + ball->vel.y * dy;
	if (vn <= 0.0f)
		return 0.0f;
	ball->vel.x -= (1.0f + bounce) * vn * dx;
	ball->vel.y -= (1.0f + bounce) * vn * dy;
	return vn;
}

Vec2 flipperTip(const Flipper* f)
{
	return (Vec2){ f->pivot.x + f->side * cosf(f->angle) * FLIPPER_LENGTH,
	               f->pivot.y + sinf(f->angle) * FLIPPER_LENGTH };
}

float collideFlipper(Ball* ball, const Flipper* f)
{
	Vec2 tip = flipperTip(f);
	float t = closestOnSegment(ball->pos, f->pivot, tip);
	float rx = (tip.x - f->pivot.x) * t, ry = (tip.y - f->pivot.y) * t;
	Vec2 contact = { f->pivot.x + rx, f->pivot.y + ry };
	Vec2 surfaceVel = { -f->omega * f->side * ry, f->omega * f->side * rx };
	float radius = FLIPPER_BASE_RADIUS + (FLIPPER_TIP_RADIUS - FLIPPER_BASE_RADIUS) * t;
	return resolve(ball, contact, radius, surfaceVel, FLIPPER_BOUNCE, 0.0f);
}

void updateFlipper(Flipper* f, bool pressed, float dt)
{
	float target = pressed ? FLIPPER_UP : FLIPPER_REST;
	f->omega = pressed ? -FLIPPER_RAISE_SPEED : FLIPPER_DROP_SPEED;
	float next = f->angle + f->omega * dt;
	if ((pressed && next <= target) || (!pressed && next >= target)) {
		next = target;
		f->omega = 0.0f;
	}
	f->angle = next;
}
