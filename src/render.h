#ifndef RENDER_H
#define RENDER_H

#include "pd_api.h"
#include "table.h"

typedef enum { SCREEN_TITLE, SCREEN_PLAYING, SCREEN_GAME_OVER } Screen;

void renderInit(PlaydateAPI* pd);
void renderResetCamera(void);
void renderFrame(const Table* table, Screen screen, uint32_t highScore);

#endif
