#include <math.h>
#include <stdio.h>

#include "table.h"

#define GAMES 500
#define MAX_FRAMES (50 * 60 * 30)

// Slow balls must roll down either flipper guide and off the resting flipper.
static int countStuckOnGuides(bool cradleFirst)
{
	int stuck = 0;
	for (int side = 0; side < 2; side++) {
		for (float x = 44.0f; x <= 100.0f; x += 1.0f) {
			Table t;
			tableNewGame(&t, 1);
			t.inLane = false;
			t.ball.pos = (Vec2){ side ? 298.0f - x : x, 591.0f + (x - 34.0f) * 0.534f };
			for (int i = 0; cradleFirst && i < 100; i++)
				tableUpdate(&t, (Input){ true, true, false });
			int frame = 0;
			while (frame < 100 && t.ball.pos.y < 660.0f) {
				tableUpdate(&t, (Input){ false, false, false });
				frame++;
			}
			if (frame == 100) {
				if (!stuck)
					printf("FAIL: ball from x=%.0f stuck at %.1f, %.1f\n", side ? 298.0f - x : x, t.ball.pos.x, t.ball.pos.y);
				stuck++;
			}
		}
	}
	printf("balls stuck on flipper guides%s: %d of 114\n", cradleFirst ? " after a cradle" : "", stuck);
	return stuck;
}

int main(void)
{
	int failures = countStuckOnGuides(false) + countStuckOnGuides(true), rescues = 0, rescueGames = 0, topReturns = 0, unfinished = 0;
	int counts[14] = { 0 }, sideDrains = 0, centerDrains = 0;
	double score = 0, frames = 0;

	for (int game = 1; game <= GAMES; game++) {
		Table t;
		tableNewGame(&t, (uint32_t)game * 7919u);
		bool fromFlippers = false, inSideLane = false;
		int frame = 0;
		for (; frame < MAX_FRAMES && !t.gameOver; frame++) {
			tableUpdate(&t, tableAutoplay(&t));
			// Beside the vertical guides, a ball outside them is in a side lane.
			if (t.ball.pos.y > 560.0f && t.ball.pos.y < 600.0f)
				inSideLane = t.ball.pos.x < RAILS[5].a.x || t.ball.pos.x > RAILS[7].a.x;
			if (t.events & EVENT_DRAIN) {
				if (inSideLane)
					sideDrains++;
				else
					centerDrains++;
			}
			for (int i = 0; i < 14; i++)
				counts[i] += (t.events >> i) & 1;
			Vec2 p = t.ball.pos;
			if (!isfinite(p.x) || !isfinite(p.y) || p.x < WALL_LEFT || p.x > WALL_RIGHT || p.y < 8.0f) {
				printf("FAIL: game %d ball escaped to %.1f, %.1f\n", game, p.x, p.y);
				failures++;
				break;
			}
			if (p.y > 600.0f)
				fromFlippers = !t.inLane;
			if (p.y < 240.0f && fromFlippers) {
				topReturns++;
				fromFlippers = false;
			}
		}
		if (frame == MAX_FRAMES)
			unfinished++;
		rescues += t.rescues;
		rescueGames += t.rescues > 0;
		score += t.score;
		frames += frame;
	}

	static const char* names[14] = { "flipper", "bumper", "sling", "target", "rollover", "spinner", "saucer",
		"bonus", "jackpot", "launch", "drain", "wall", "eject", "game over" };
	for (int i = 0; i < 14; i++)
		printf("%-10s %8.2f per game\n", names[i], (double)counts[i] / GAMES);
	printf("score %.0f, length %.1f s, shots to top %.2f per game\n", score / GAMES, frames / GAMES / 50, (double)topReturns / GAMES);
	double sideDrainsPerMinute = sideDrains / (frames / 50 / 60);
	printf("drains: %d side (%.2f per minute), %d center\n", sideDrains, sideDrainsPerMinute, centerDrains);
	printf("stuck-ball rescues %d in %d games, unfinished games %d\n", rescues, rescueGames, unfinished);

	if (unfinished || rescues > GAMES / 10 || !topReturns || sideDrainsPerMinute > 1.0)
		failures++;
	printf(failures ? "FAILED\n" : "PASSED\n");
	return failures != 0;
}
