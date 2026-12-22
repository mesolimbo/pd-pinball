#ifndef TABLE_H
#define TABLE_H

#include <stdbool.h>
#include <stdint.h>

#include "physics.h"

#define TABLE_WIDTH 320
#define TABLE_HEIGHT 720

#define WALL_LEFT 8.0f
#define WALL_RIGHT 312.0f
#define LANE_X 290.0f
#define LANE_TOP 172.0f
#define LANE_FLOOR 700.0f
#define ARCH_X 160.0f
#define ARCH_Y 160.0f
#define ARCH_RADIUS 152.0f
#define GATE_RIGHT_Y 148.0f

#define BALLS_PER_GAME 3
#define MAX_MULTIPLIER 5

#define BUMPER_COUNT 4
#define BLOCK_COUNT 4
#define SLING_COUNT 2
#define RAIL_COUNT 9
#define TARGET_COUNT 6
#define TARGETS_PER_BANK 3
#define ROLLOVER_COUNT 3
#define SPINNER_COUNT 2
#define MAX_BLOCK_POINTS 4

enum {
	EVENT_FLIPPER = 1 << 0,
	EVENT_BUMPER = 1 << 1,
	EVENT_SLING = 1 << 2,
	EVENT_TARGET = 1 << 3,
	EVENT_ROLLOVER = 1 << 4,
	EVENT_SPINNER = 1 << 5,
	EVENT_SAUCER = 1 << 6,
	EVENT_BONUS = 1 << 7,
	EVENT_JACKPOT = 1 << 8,
	EVENT_LAUNCH = 1 << 9,
	EVENT_DRAIN = 1 << 10,
	EVENT_WALL = 1 << 11,
	EVENT_EJECT = 1 << 12,
	EVENT_GAME_OVER = 1 << 13,
};

typedef struct { Vec2 pos; float radius; } Bumper;
typedef struct { Vec2 a, b; float radius; } Rail;
typedef struct { int count; Vec2 points[MAX_BLOCK_POINTS]; } Block;
typedef struct { Vec2 points[3]; } Sling; // the face from points[0] to points[1] kicks

extern const Bumper BUMPERS[BUMPER_COUNT];
extern const Rail RAILS[RAIL_COUNT];
extern const Block BLOCKS[BLOCK_COUNT];
extern const Sling SLINGS[SLING_COUNT];
extern const Rail TARGETS[TARGET_COUNT];
extern const Vec2 ROLLOVERS[ROLLOVER_COUNT];
extern const Vec2 SPINNERS[SPINNER_COUNT];
extern const Vec2 SAUCER;
#define SAUCER_RADIUS 11.0f
#define SPINNER_HALF_WIDTH 20.0f

typedef struct { bool left, right, plunger; } Input;

typedef struct {
	Ball ball;
	Flipper flippers[2];
	uint32_t score;
	int ballNumber;
	int multiplier;
	bool gameOver;
	bool inLane;
	bool jackpotLit;
	bool targetDown[TARGET_COUNT];
	bool bankDone[2];
	bool rolloverLit[ROLLOVER_COUNT];
	float plunger; // 0 to 1
	float ballSave;
	bool saveUsed;
	float saucerHold;
	float saucerCooldown;
	float bumperFlash[BUMPER_COUNT];
	float slingFlash[SLING_COUNT];
	float spinnerAngle[SPINNER_COUNT];
	float spinnerSpeed[SPINNER_COUNT];
	float stillTime;
	int rescues;
	const char* message;
	float messageTime;
	uint32_t events; // events from the latest tableUpdate
	uint32_t random;
} Table;

void tableNewGame(Table* table, uint32_t seed);
void tableUpdate(Table* table, Input input); // advances 1/50 second
Input tableAutoplay(const Table* table);

#endif
