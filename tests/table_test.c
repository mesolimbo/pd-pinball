#include <math.h>
#include <stdio.h>

#include "table.h"

#define GAMES 500
#define MAX_FRAMES (50 * 60 * 30)

int main(void)
{
	int failures = 0, rescues = 0, rescueGames = 0, topReturns = 0, unfinished = 0;
	int counts[14] = { 0 };
	double score = 0, frames = 0;

	for (int game = 1; game <= GAMES; game++) {
		Table t;
		tableNewGame(&t, (uint32_t)game * 7919u);
		bool fromFlippers = false;
		int frame = 0;
		for (; frame < MAX_FRAMES && !t.gameOver; frame++) {
			tableUpdate(&t, tableAutoplay(&t));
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
	printf("stuck-ball rescues %d in %d games, unfinished games %d\n", rescues, rescueGames, unfinished);

	if (unfinished || rescues > GAMES / 10 || !topReturns)
		failures++;
	printf(failures ? "FAILED\n" : "PASSED\n");
	return failures != 0;
}
