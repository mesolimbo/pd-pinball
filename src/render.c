#include "render.h"

#include <math.h>
#include <string.h>

#define SCREEN_HEIGHT LCD_ROWS
#define PANEL_WIDTH (LCD_COLUMNS - TABLE_WIDTH)
#define CAMERA_MAX (TABLE_HEIGHT - SCREEN_HEIGHT)
#define CAMERA_MARGIN 45.0f

#define DITHER(a, b, c, d) { a, b, c, d, a, b, c, d, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }

static const LCDPattern LIGHT = DITHER(0x77, 0xFF, 0xDD, 0xFF);
static const LCDPattern GRAY = DITHER(0xAA, 0x55, 0xAA, 0x55);

static PlaydateAPI* pd;
static LCDBitmap* background;
static LCDFont* font;
static float camera = CAMERA_MAX;

static void disc(Vec2 center, float radius, float y, LCDColor color)
{
	int size = (int)(radius * 2.0f + 0.5f);
	pd->graphics->fillEllipse((int)(center.x - radius + 0.5f), (int)(center.y - radius + 0.5f) - (int)y, size, size, 0, 0, color);
}

static void ring(Vec2 center, float radius, int width, float y, LCDColor color)
{
	int size = (int)(radius * 2.0f + 0.5f);
	pd->graphics->drawEllipse((int)(center.x - radius + 0.5f), (int)(center.y - radius + 0.5f) - (int)y, size, size, width, 0, 0, color);
}

static void line(Vec2 a, Vec2 b, int width, float y, LCDColor color)
{
	pd->graphics->drawLine((int)a.x, (int)(a.y - y), (int)b.x, (int)(b.y - y), width, color);
}

static void polygon(const Vec2* points, int count, float y, LCDColor color)
{
	int coords[2 * MAX_BLOCK_POINTS];
	for (int i = 0; i < count; i++) {
		coords[2 * i] = (int)(points[i].x + 0.5f);
		coords[2 * i + 1] = (int)(points[i].y - y + 0.5f);
	}
	pd->graphics->fillPolygon(count, coords, color, kPolygonFillNonZero);
}

static void capsule(Vec2 a, Vec2 b, float radius, float y, LCDColor color)
{
	line(a, b, (int)(radius * 2.0f), y, color);
	disc(a, radius, y, color);
	disc(b, radius, y, color);
}

static void text(const char* string, int centerX, int y)
{
	size_t length = strlen(string);
	int width = pd->graphics->getTextWidth(font, string, length, kASCIIEncoding, 0);
	pd->graphics->drawText(string, length, kASCIIEncoding, centerX - width / 2, y);
}

static void number(uint32_t value, const char* prefix, int centerX, int y)
{
	char digits[12], buffer[24];
	int count = 0, length = 0;
	do {
		digits[count++] = (char)('0' + value % 10);
		value /= 10;
	} while (value);
	while (*prefix)
		buffer[length++] = *prefix++;
	while (count)
		buffer[length++] = digits[--count];
	buffer[length] = 0;
	text(buffer, centerX, y);
}

static void drawBackground(void)
{
	pd->graphics->fillRect(0, 0, TABLE_WIDTH, TABLE_HEIGHT, kColorBlack);
	disc((Vec2){ ARCH_X, ARCH_Y }, ARCH_RADIUS, 0, kColorWhite);
	pd->graphics->fillRect((int)WALL_LEFT, (int)ARCH_Y, (int)(WALL_RIGHT - WALL_LEFT), TABLE_HEIGHT, kColorWhite);

	// Floor art, which also makes scrolling easy to follow
	ring(SAUCER, 62, 14, 0, (LCDColor)LIGHT);
	ring(SAUCER, 34, 8, 0, (LCDColor)LIGHT);
	for (int i = 0; i < 4; i++) {
		float y = 465.0f + (float)i * 32.0f;
		polygon((Vec2[]){ { 149, y - 18 }, { 176, y + 6 }, { 149, y - 4 }, { 122, y + 6 } }, 4, 0, (LCDColor)LIGHT);
	}
	for (int i = 0; i < 10; i++) {
		float y = 230.0f + (float)i * 42.0f;
		polygon((Vec2[]){ { 301, y - 8 }, { 308, y + 4 }, { 294, y + 4 } }, 3, 0, (LCDColor)GRAY);
	}

	for (int i = 0; i < BLOCK_COUNT; i++)
		polygon(BLOCKS[i].points, BLOCKS[i].count, 0, kColorBlack);
	for (int i = 0; i < RAIL_COUNT; i++)
		capsule(RAILS[i].a, RAILS[i].b, RAILS[i].radius, 0, kColorBlack);
	line((Vec2){ LANE_X, LANE_TOP }, (Vec2){ WALL_RIGHT, GATE_RIGHT_Y }, 2, 0, (LCDColor)GRAY);
}

void renderInit(PlaydateAPI* playdate)
{
	pd = playdate;
	const char* error = NULL;
	font = pd->graphics->loadFont("/System/Fonts/Asheville-Sans-14-Bold.pft", &error);
	if (!font)
		pd->system->error("Could not load font: %s", error);
	pd->graphics->setFont(font);

	background = pd->graphics->newBitmap(TABLE_WIDTH, TABLE_HEIGHT, kColorWhite);
	pd->graphics->pushContext(background);
	drawBackground();
	pd->graphics->popContext();
}

void renderResetCamera(void)
{
	camera = CAMERA_MAX;
}

static void updateCamera(const Ball* ball)
{
	// Look ahead in the direction of travel, but always keep the ball in view.
	float target = ball->pos.y - SCREEN_HEIGHT / 2 + ball->vel.y * 0.08f;
	camera += (target - camera) * 0.16f;
	camera = fminf(camera, ball->pos.y - CAMERA_MARGIN);
	camera = fmaxf(camera, ball->pos.y - (SCREEN_HEIGHT - CAMERA_MARGIN));
	camera = fmaxf(0.0f, fminf(CAMERA_MAX, camera));
}

static void drawFeatures(const Table* t, float y)
{
	for (int i = 0; i < ROLLOVER_COUNT; i++) {
		if (t->rolloverLit[i])
			disc(ROLLOVERS[i], 7, y, kColorBlack);
		else
			ring(ROLLOVERS[i], 7, 2, y, kColorBlack);
	}

	for (int i = 0; i < SPINNER_COUNT; i++) {
		int height = 2 + (int)(fabsf(sinf(t->spinnerAngle[i])) * 12.0f);
		int left = (int)(SPINNERS[i].x - SPINNER_HALF_WIDTH), top = (int)(SPINNERS[i].y - y) - height / 2;
		pd->graphics->fillRect(left, top, (int)SPINNER_HALF_WIDTH * 2, height, (LCDColor)GRAY);
		pd->graphics->drawRect(left, top, (int)SPINNER_HALF_WIDTH * 2, height, kColorBlack);
	}

	bool blink = t->jackpotLit && (pd->system->getCurrentTimeMilliseconds() / 200) % 2;
	disc(SAUCER, SAUCER_RADIUS + 3, y, blink ? kColorWhite : kColorBlack);
	ring(SAUCER, SAUCER_RADIUS + 3, 2, y, kColorBlack);
	disc(SAUCER, SAUCER_RADIUS - 2, y, (LCDColor)GRAY);

	for (int i = 0; i < TARGET_COUNT; i++)
		if (!t->targetDown[i]) {
			int left = (int)(TARGETS[i].a.x - TARGETS[i].radius), top = (int)(TARGETS[i].a.y - y);
			int height = (int)(TARGETS[i].b.y - TARGETS[i].a.y);
			pd->graphics->fillRect(left - 1, top - 3, 8, height + 6, kColorBlack);
			pd->graphics->fillRect(left + 1, top - 1, 4, height + 2, kColorWhite);
		}

	for (int i = 0; i < BUMPER_COUNT; i++) {
		const Bumper* b = &BUMPERS[i];
		bool lit = t->bumperFlash[i] > 0.0f;
		disc(b->pos, b->radius + (lit ? 3 : 0), y, kColorBlack);
		disc(b->pos, b->radius - 4, y, kColorWhite);
		disc(b->pos, b->radius - 7, y, lit ? kColorWhite : kColorBlack);
	}

	for (int i = 0; i < SLING_COUNT; i++) {
		const Vec2* p = SLINGS[i].points;
		polygon(p, 3, y, t->slingFlash[i] > 0.0f ? kColorBlack : (LCDColor)GRAY);
		for (int j = 0; j < 3; j++)
			line(p[j], p[(j + 1) % 3], j == 0 ? 4 : 2, y, kColorBlack);
	}
}

static void drawFlipper(const Flipper* f, float y)
{
	Vec2 tip = flipperTip(f);
	float nx = -(tip.y - f->pivot.y) / FLIPPER_LENGTH, ny = (tip.x - f->pivot.x) / FLIPPER_LENGTH;
	Vec2 body[4] = {
		{ f->pivot.x + nx * FLIPPER_BASE_RADIUS, f->pivot.y + ny * FLIPPER_BASE_RADIUS },
		{ tip.x + nx * FLIPPER_TIP_RADIUS, tip.y + ny * FLIPPER_TIP_RADIUS },
		{ tip.x - nx * FLIPPER_TIP_RADIUS, tip.y - ny * FLIPPER_TIP_RADIUS },
		{ f->pivot.x - nx * FLIPPER_BASE_RADIUS, f->pivot.y - ny * FLIPPER_BASE_RADIUS },
	};
	polygon(body, 4, y, kColorBlack);
	disc(f->pivot, FLIPPER_BASE_RADIUS, y, kColorBlack);
	disc(tip, FLIPPER_TIP_RADIUS, y, kColorBlack);
	disc(f->pivot, 3, y, kColorWhite);
}

static void drawBall(const Ball* ball, float y)
{
	disc(ball->pos, BALL_RADIUS + 1, y, kColorWhite);
	disc(ball->pos, BALL_RADIUS, y, kColorBlack);
	disc((Vec2){ ball->pos.x - 2, ball->pos.y - 2 }, 2, y, kColorWhite);
}

static void drawPlunger(const Table* t, float y)
{
	int top = (int)(LANE_FLOOR - y + t->plunger * 14.0f);
	pd->graphics->fillRect((int)LANE_X + 3, top, (int)(WALL_RIGHT - LANE_X) - 4, 4, kColorBlack);
	pd->graphics->fillRect((int)LANE_X + 9, top, 4, SCREEN_HEIGHT, kColorBlack);
}

static void drawPanel(const Table* t, uint32_t highScore)
{
	int center = TABLE_WIDTH + PANEL_WIDTH / 2;
	pd->graphics->fillRect(TABLE_WIDTH, 0, PANEL_WIDTH, SCREEN_HEIGHT, kColorBlack);
	pd->graphics->setDrawMode(kDrawModeFillWhite);
	text("SCORE", center, 8);
	number(t->score, "", center, 26);
	text("HIGH", center, 58);
	number(highScore, "", center, 76);
	text("BALL", center, 108);
	number((uint32_t)t->ballNumber, "", center, 126);
	text("BONUS", center, 158);
	number((uint32_t)t->multiplier, "x", center, 176);
	if (t->ballSave > 0.0f)
		text("SAVE ON", center, 212);
	pd->graphics->setDrawMode(kDrawModeCopy);

	if (t->plunger > 0.0f) {
		pd->graphics->drawRect(TABLE_WIDTH + 8, 214, PANEL_WIDTH - 16, 12, kColorWhite);
		pd->graphics->fillRect(TABLE_WIDTH + 10, 216, (int)((PANEL_WIDTH - 20) * t->plunger), 8, kColorWhite);
	}
}

static void drawBox(int y, const char* first, const char* second)
{
	int height = second ? 58 : 30, x = 60, width = TABLE_WIDTH - 2 * x;
	pd->graphics->fillRect(x, y, width, height, kColorBlack);
	pd->graphics->drawRect(x + 2, y + 2, width - 4, height - 4, kColorWhite);
	pd->graphics->setDrawMode(kDrawModeFillWhite);
	text(first, TABLE_WIDTH / 2, y + 8);
	if (second)
		text(second, TABLE_WIDTH / 2, y + 32);
	pd->graphics->setDrawMode(kDrawModeCopy);
}

void renderFrame(const Table* t, Screen screen, uint32_t highScore)
{
	updateCamera(&t->ball);
	float y = floorf(camera);

	pd->graphics->drawBitmap(background, 0, -(int)y, kBitmapUnflipped);
	drawFeatures(t, y);
	drawPlunger(t, y);
	drawFlipper(&t->flippers[0], y);
	drawFlipper(&t->flippers[1], y);
	drawBall(&t->ball, y);
	drawPanel(t, highScore);

	if (screen == SCREEN_TITLE)
		drawBox(91, "PD PINBALL", "Press A to start");
	else if (screen == SCREEN_GAME_OVER)
		drawBox(91, "GAME OVER", "Press A to play");
	else if (t->messageTime > 0.0f)
		drawBox(8, t->message, NULL);
	else if (t->inLane && t->ball.vel.y == 0.0f && t->plunger == 0.0f && t->ballNumber == 1)
		drawBox(8, "Hold Down or B", NULL);
}
