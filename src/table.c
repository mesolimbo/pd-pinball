#include "table.h"

#include <math.h>
#include <string.h>

#define SUBSTEPS 10
#define FRAME_TIME 0.02f
#define STEP_TIME (FRAME_TIME / SUBSTEPS)
#define GRAVITY 500.0f
#define DRAG 0.06f
// Keeps movement per substep below the ball radius so it can't cross a wall.
#define MAX_SPEED 1500.0f

#define WALL_BOUNCE 0.45f
#define LAUNCH_X 301.0f
#define LAUNCH_MIN 780.0f
#define LAUNCH_RANGE 480.0f
#define PLUNGER_TIME 0.9f
#define BALL_SAVE_TIME 10.0f
#define FLASH_TIME 0.12f

// The playfield, without the launch lane, is symmetric about x = 149.
#define MIRROR(x) (298.0f - (x))

const Bumper BUMPERS[BUMPER_COUNT] = {
	{ { 100, 175 }, 18 }, { { MIRROR(100), 175 }, 18 }, { { 149, 235 }, 18 }, { { 149, 415 }, 14 },
};

const Rail RAILS[RAIL_COUNT] = {
	{ { LANE_X, LANE_TOP }, { LANE_X, TABLE_HEIGHT + 20 }, 2 },
	// Top lane dividers
	{ { 95, 82 }, { 95, 110 }, 3 },
	{ { 131, 82 }, { 131, 110 }, 3 },
	{ { 167, 82 }, { 167, 110 }, 3 },
	{ { 203, 82 }, { 203, 110 }, 3 },
	// Flipper guides, set just above the flipper surface so a slow ball cannot catch on the pivot
	{ { 28, 525 }, { 28, 599.3f }, 2 },
	{ { 28, 599.3f }, { 92, 633.5f }, 2 },
	{ { MIRROR(28), 525 }, { MIRROR(28), 599.3f }, 2 },
	{ { MIRROR(28), 599.3f }, { MIRROR(92), 633.5f }, 2 },
};

const Block BLOCKS[BLOCK_COUNT] = {
	{ 4, { { 8, 270 }, { 20, 296 }, { 20, 390 }, { 8, 412 } } },
	{ 4, { { LANE_X, 270 }, { MIRROR(20), 296 }, { MIRROR(20), 390 }, { LANE_X, 412 } } },
	{ 3, { { 8, 462 }, { 26, 495 }, { 8, 520 } } },
	{ 3, { { LANE_X, 462 }, { MIRROR(26), 495 }, { LANE_X, 520 } } },
};

const Sling SLINGS[SLING_COUNT] = {
	{ { { 62, 530 }, { 98, 600 }, { 62, 580 } } },
	{ { { MIRROR(62), 530 }, { MIRROR(98), 600 }, { MIRROR(62), 580 } } },
};

const Rail TARGETS[TARGET_COUNT] = {
	{ { 23, 303 }, { 23, 321 }, 3 },
	{ { 23, 334 }, { 23, 352 }, 3 },
	{ { 23, 365 }, { 23, 383 }, 3 },
	{ { MIRROR(23), 303 }, { MIRROR(23), 321 }, 3 },
	{ { MIRROR(23), 334 }, { MIRROR(23), 352 }, 3 },
	{ { MIRROR(23), 365 }, { MIRROR(23), 383 }, 3 },
};

const Vec2 ROLLOVERS[ROLLOVER_COUNT] = { { 113, 96 }, { 149, 96 }, { 185, 96 } };
const Vec2 SPINNERS[SPINNER_COUNT] = { { 34, 236 }, { MIRROR(34), 236 } };
const Vec2 SAUCER = { 149, 305 };

static float randomUnit(Table* t)
{
	t->random ^= t->random << 13;
	t->random ^= t->random >> 17;
	t->random ^= t->random << 5;
	return (float)(t->random & 0xFFFF) / 65536.0f;
}

static void addScore(Table* t, uint32_t points)
{
	t->score += points * (uint32_t)t->multiplier;
}

static void showMessage(Table* t, const char* message)
{
	t->message = message;
	t->messageTime = 1.6f;
}

static void serveBall(Table* t)
{
	t->ball = (Ball){ { LAUNCH_X, LANE_FLOOR - BALL_RADIUS }, { 0, 0 } };
	t->inLane = true;
	t->plunger = 0.0f;
	t->ballSave = 0.0f;
	t->saucerHold = 0.0f;
	t->stillTime = 0.0f;
}

void tableNewGame(Table* t, uint32_t seed)
{
	memset(t, 0, sizeof *t);
	t->random = seed ? seed : 1;
	t->ballNumber = 1;
	t->multiplier = 1;
	t->flippers[0] = (Flipper){ { 92, 640 }, 1.0f, FLIPPER_REST, 0.0f };
	t->flippers[1] = (Flipper){ { MIRROR(92), 640 }, -1.0f, FLIPPER_REST, 0.0f };
	serveBall(t);
}

static void drainBall(Table* t)
{
	t->events |= EVENT_DRAIN;
	if (t->ballSave > 0.0f) {
		t->saveUsed = true;
		serveBall(t);
		showMessage(t, "BALL SAVED");
		return;
	}
	if (t->ballNumber >= BALLS_PER_GAME) {
		t->gameOver = true;
		t->events |= EVENT_GAME_OVER;
		return;
	}
	t->ballNumber++;
	t->saveUsed = false;
	t->multiplier = 1;
	memset(t->rolloverLit, 0, sizeof t->rolloverLit);
	serveBall(t);
}

static void hitTarget(Table* t, int index)
{
	int bank = index / TARGETS_PER_BANK;
	bool* targets = &t->targetDown[bank * TARGETS_PER_BANK];
	t->targetDown[index] = true;
	t->events |= EVENT_TARGET;
	addScore(t, 250);
	for (int i = 0; i < TARGETS_PER_BANK; i++)
		if (!targets[i])
			return;

	memset(targets, 0, TARGETS_PER_BANK * sizeof *targets);
	t->bankDone[bank] = true;
	t->events |= EVENT_BONUS;
	addScore(t, 2500);
	if (t->bankDone[0] && t->bankDone[1] && !t->jackpotLit) {
		t->jackpotLit = true;
		showMessage(t, "JACKPOT IS LIT");
	} else {
		showMessage(t, "TARGET BONUS");
	}
}

static void collideStatics(Table* t)
{
	Ball* ball = &t->ball;
	float impact = 0.0f;

	impact += collideInsideArch(ball, (Vec2){ ARCH_X, ARCH_Y }, ARCH_RADIUS, 0.2f);
	impact += collideSegment(ball, (Vec2){ WALL_LEFT, ARCH_Y }, (Vec2){ WALL_LEFT, TABLE_HEIGHT + 20 }, 0, WALL_BOUNCE, 0);
	impact += collideSegment(ball, (Vec2){ WALL_RIGHT, ARCH_Y }, (Vec2){ WALL_RIGHT, TABLE_HEIGHT }, 0, WALL_BOUNCE, 0);
	impact += collideSegment(ball, (Vec2){ LANE_X, LANE_FLOOR }, (Vec2){ WALL_RIGHT, LANE_FLOOR }, 0, 0.2f, 0);
	impact += collideOneWay(ball, (Vec2){ LANE_X, LANE_TOP }, (Vec2){ WALL_RIGHT, GATE_RIGHT_Y }, 0.3f);
	for (int i = 0; i < RAIL_COUNT; i++)
		impact += collideSegment(ball, RAILS[i].a, RAILS[i].b, RAILS[i].radius, WALL_BOUNCE, 0);
	for (int i = 0; i < BLOCK_COUNT; i++)
		for (int j = 0; j < BLOCKS[i].count; j++)
			impact += collideSegment(ball, BLOCKS[i].points[j], BLOCKS[i].points[(j + 1) % BLOCKS[i].count], 0, WALL_BOUNCE, 0);

	if (impact > 200.0f)
		t->events |= EVENT_WALL;
}

static void collideFeatures(Table* t)
{
	Ball* ball = &t->ball;

	for (int i = 0; i < BUMPER_COUNT; i++) {
		if (collideSegment(ball, BUMPERS[i].pos, BUMPERS[i].pos, BUMPERS[i].radius, 0.6f, 380.0f) > 0.0f) {
			// A small random push here and on the slingshots stops endless repeating bounces.
			ball->vel.x += (randomUnit(t) - 0.5f) * 60.0f;
			t->bumperFlash[i] = FLASH_TIME;
			t->events |= EVENT_BUMPER;
			addScore(t, 100);
		}
	}

	for (int i = 0; i < SLING_COUNT; i++) {
		const Vec2* p = SLINGS[i].points;
		if (collideSegment(ball, p[0], p[1], 0, 0.5f, 250.0f) > 0.0f) {
			ball->vel.x += (randomUnit(t) - 0.5f) * 60.0f;
			t->slingFlash[i] = FLASH_TIME;
			t->events |= EVENT_SLING;
			addScore(t, 10);
		}
		collideSegment(ball, p[1], p[2], 0, WALL_BOUNCE, 0);
		collideSegment(ball, p[2], p[0], 0, WALL_BOUNCE, 0);
	}

	for (int i = 0; i < TARGET_COUNT; i++)
		if (!t->targetDown[i] && collideSegment(ball, TARGETS[i].a, TARGETS[i].b, TARGETS[i].radius, 0.5f, 0) > 20.0f)
			hitTarget(t, i);

	for (int i = 0; i < 2; i++)
		collideFlipper(ball, &t->flippers[i]);
}

static void checkRollovers(Table* t)
{
	for (int i = 0; i < ROLLOVER_COUNT; i++) {
		if (t->rolloverLit[i] || fabsf(t->ball.pos.x - ROLLOVERS[i].x) > 15.0f || fabsf(t->ball.pos.y - ROLLOVERS[i].y) > 6.0f)
			continue;
		t->rolloverLit[i] = true;
		t->events |= EVENT_ROLLOVER;
		addScore(t, 500);
		if (!(t->rolloverLit[0] && t->rolloverLit[1] && t->rolloverLit[2]))
			continue;
		memset(t->rolloverLit, 0, sizeof t->rolloverLit);
		addScore(t, 1000);
		if (t->multiplier < MAX_MULTIPLIER)
			t->multiplier++;
		t->events |= EVENT_BONUS;
		showMessage(t, "MULTIPLIER UP");
	}
}

static void checkSpinners(Table* t, float previousY)
{
	for (int i = 0; i < SPINNER_COUNT; i++) {
		bool crossed = (previousY < SPINNERS[i].y) != (t->ball.pos.y < SPINNERS[i].y);
		if (crossed && fabsf(t->ball.pos.x - SPINNERS[i].x) < SPINNER_HALF_WIDTH)
			t->spinnerSpeed[i] = 8.0f + fabsf(t->ball.vel.y) * 0.07f;
	}
}

static void checkSaucer(Table* t)
{
	float dx = t->ball.pos.x - SAUCER.x, dy = t->ball.pos.y - SAUCER.y;
	float speedSq = t->ball.vel.x * t->ball.vel.x + t->ball.vel.y * t->ball.vel.y;
	if (t->saucerCooldown > 0.0f || dx * dx + dy * dy > 81.0f || speedSq > 480.0f * 480.0f)
		return;

	t->ball.pos = SAUCER;
	t->ball.vel = (Vec2){ 0, 0 };
	t->saucerHold = 1.0f;
	if (t->jackpotLit) {
		t->jackpotLit = false;
		t->bankDone[0] = t->bankDone[1] = false;
		addScore(t, 25000);
		t->events |= EVENT_JACKPOT;
		showMessage(t, "JACKPOT!");
	} else {
		addScore(t, 1000);
		t->events |= EVENT_SAUCER;
	}
}

static void moveBall(Table* t)
{
	Ball* ball = &t->ball;
	float previousY = ball->pos.y;

	ball->vel.y += GRAVITY * STEP_TIME;
	ball->vel.x *= 1.0f - DRAG * STEP_TIME;
	ball->vel.y *= 1.0f - DRAG * STEP_TIME;
	float speed = sqrtf(ball->vel.x * ball->vel.x + ball->vel.y * ball->vel.y);
	if (speed > MAX_SPEED) {
		ball->vel.x *= MAX_SPEED / speed;
		ball->vel.y *= MAX_SPEED / speed;
	}
	ball->pos.x += ball->vel.x * STEP_TIME;
	ball->pos.y += ball->vel.y * STEP_TIME;

	collideFeatures(t);
	collideStatics(t);
	checkRollovers(t);
	checkSpinners(t, previousY);
	checkSaucer(t);

	bool inLane = ball->pos.x > LANE_X && ball->pos.y > GATE_RIGHT_Y;
	if (t->inLane && !inLane && !t->saveUsed)
		t->ballSave = BALL_SAVE_TIME;
	t->inLane = inLane;
	if (ball->pos.y > TABLE_HEIGHT + BALL_RADIUS)
		drainBall(t);
}

static void updatePlunger(Table* t, bool held)
{
	bool ready = t->inLane && t->ball.pos.y > LANE_FLOOR - BALL_RADIUS - 3.0f;
	if (!ready) {
		t->plunger = 0.0f;
	} else if (held) {
		t->plunger = fminf(1.0f, t->plunger + FRAME_TIME / PLUNGER_TIME);
	} else if (t->plunger > 0.0f) {
		t->ball.vel.y = -(LAUNCH_MIN + LAUNCH_RANGE * t->plunger);
		t->plunger = 0.0f;
		t->events |= EVENT_LAUNCH;
	}
}

static void rescueStillBall(Table* t, Vec2 start, Input input)
{
	float moved = fabsf(t->ball.pos.x - start.x) + fabsf(t->ball.pos.y - start.y);
	bool mayRest = t->inLane || t->saucerHold > 0.0f || input.left || input.right;
	t->stillTime = (mayRest || moved > 0.3f) ? 0.0f : t->stillTime + FRAME_TIME;
	if (t->stillTime < 2.0f)
		return;
	t->ball.vel = (Vec2){ (randomUnit(t) - 0.5f) * 300.0f, -200.0f };
	t->stillTime = 0.0f;
	t->rescues++;
}

static void countDown(float* timer)
{
	*timer = fmaxf(0.0f, *timer - FRAME_TIME);
}

static void updateTimers(Table* t)
{
	countDown(&t->ballSave);
	countDown(&t->saucerCooldown);
	countDown(&t->messageTime);
	for (int i = 0; i < BUMPER_COUNT; i++)
		countDown(&t->bumperFlash[i]);
	for (int i = 0; i < SLING_COUNT; i++)
		countDown(&t->slingFlash[i]);

	for (int i = 0; i < SPINNER_COUNT; i++) {
		if (t->spinnerSpeed[i] <= 0.0f)
			continue;
		t->spinnerAngle[i] += t->spinnerSpeed[i] * FRAME_TIME;
		t->spinnerSpeed[i] = fmaxf(0.0f, t->spinnerSpeed[i] - 60.0f * FRAME_TIME);
		while (t->spinnerAngle[i] >= 3.14159f) {
			t->spinnerAngle[i] -= 3.14159f;
			t->events |= EVENT_SPINNER;
			addScore(t, 50);
		}
	}
}

void tableUpdate(Table* t, Input input)
{
	t->events = 0;
	if (t->gameOver)
		return;

	bool pressed[2] = { input.left, input.right };
	for (int i = 0; i < 2; i++)
		if (pressed[i] && t->flippers[i].angle == FLIPPER_REST)
			t->events |= EVENT_FLIPPER;

	updatePlunger(t, input.plunger);
	if (t->saucerHold > 0.0f) {
		countDown(&t->saucerHold);
		if (t->saucerHold <= 0.0f) {
			t->ball.vel = (Vec2){ (randomUnit(t) - 0.5f) * 400.0f, -330.0f };
			t->saucerCooldown = 0.5f;
			t->events |= EVENT_EJECT;
		}
	}

	Vec2 start = t->ball.pos;
	for (int step = 0; step < SUBSTEPS && !t->gameOver; step++) {
		for (int i = 0; i < 2; i++)
			updateFlipper(&t->flippers[i], pressed[i], STEP_TIME);
		if (t->saucerHold <= 0.0f)
			moveBall(t);
	}
	rescueStillBall(t, start, input);
	updateTimers(t);
}

Input tableAutoplay(const Table* t)
{
	const Ball* ball = &t->ball;
	Input input = { false, false, false };
	if (t->inLane) {
		float target = 0.2f + (float)(t->score % 7) * 0.1f;
		input.plunger = t->plunger < target;
		return input;
	}
	bool inReach = ball->pos.y > 612.0f && ball->pos.y < 668.0f && ball->vel.y > -50.0f;
	input.left = inReach && ball->pos.x > 104.0f && ball->pos.x < 150.0f;
	input.right = inReach && ball->pos.x >= 148.0f && ball->pos.x < 194.0f;
	return input;
}
