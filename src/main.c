#include "pd_api.h"
#include "render.h"
#include "sound.h"
#include "table.h"

#define HIGH_SCORE_FILE "highscore"
#define GAME_OVER_INPUT_DELAY 40
#define GAME_OVER_FRAMES 500

static PlaydateAPI* pd;
static Table table;
static Screen screen;
static int screenFrames;
static uint32_t highScore;

static void loadHighScore(void)
{
	SDFile* file = pd->file->open(HIGH_SCORE_FILE, kFileReadData);
	if (!file)
		return;
	uint32_t saved;
	if (pd->file->read(file, &saved, sizeof saved) == sizeof saved)
		highScore = saved;
	pd->file->close(file);
}

static void saveHighScore(void)
{
	if (table.score <= highScore)
		return;
	highScore = table.score;
	SDFile* file = pd->file->open(HIGH_SCORE_FILE, kFileWrite);
	if (!file) {
		pd->system->logToConsole("Could not save high score: %s", pd->file->geterr());
		return;
	}
	pd->file->write(file, &highScore, sizeof highScore);
	pd->file->close(file);
}

static void showScreen(Screen next)
{
	screen = next;
	screenFrames = 0;
	if (next == SCREEN_GAME_OVER)
		return;
	tableNewGame(&table, pd->system->getCurrentTimeMilliseconds() + pd->system->getSecondsSinceEpoch(NULL));
	renderResetCamera();
}

static void onNewGame(void* userdata)
{
	(void)userdata;
	showScreen(SCREEN_PLAYING);
}

static int update(void* userdata)
{
	(void)userdata;
	PDButtons held, pushed;
	pd->system->getButtonState(&held, &pushed, NULL);
	screenFrames++;

	switch (screen) {
	case SCREEN_TITLE:
		tableUpdate(&table, tableAutoplay(&table));
		if (pushed & kButtonA)
			showScreen(SCREEN_PLAYING);
		else if (table.gameOver)
			showScreen(SCREEN_TITLE);
		break;
	case SCREEN_PLAYING:
		tableUpdate(&table, (Input){ held & kButtonLeft, held & kButtonA, held & (kButtonDown | kButtonB) });
		soundPlayEvents(table.events);
		if (table.gameOver) {
			saveHighScore();
			showScreen(SCREEN_GAME_OVER);
		}
		break;
	case SCREEN_GAME_OVER:
		if (screenFrames > GAME_OVER_INPUT_DELAY && (pushed & kButtonA))
			showScreen(SCREEN_PLAYING);
		else if (screenFrames > GAME_OVER_FRAMES)
			showScreen(SCREEN_TITLE);
		break;
	}

	renderFrame(&table, screen, highScore);
	return 1;
}

#ifdef _WINDLL
__declspec(dllexport)
#endif
int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, uint32_t arg)
{
	(void)arg;
	if (event != kEventInit)
		return 0;

	pd = playdate;
	pd->display->setRefreshRate(50);
	renderInit(pd);
	soundInit(pd);
	loadHighScore();
	pd->system->addMenuItem("new game", onNewGame, NULL);
	showScreen(SCREEN_TITLE);
	pd->system->setUpdateCallback(update, NULL);
	return 0;
}
