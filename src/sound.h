#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

#include "pd_api.h"

void soundInit(PlaydateAPI* pd);
void soundPlayEvents(uint32_t events);

#endif
