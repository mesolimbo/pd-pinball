#include "sound.h"

#include "table.h"

static PlaydateAPI* pd;
static PDSynth* thump;
static PDSynth* bell;
static PDSynth* chime;

static PDSynth* makeSynth(SoundWaveform waveform, float decay)
{
	PDSynth* synth = pd->sound->synth->newSynth();
	pd->sound->synth->setWaveform(synth, waveform);
	pd->sound->synth->setAttackTime(synth, 0.001f);
	pd->sound->synth->setDecayTime(synth, decay);
	pd->sound->synth->setSustainLevel(synth, 0.0f);
	pd->sound->synth->setReleaseTime(synth, 0.02f);
	return synth;
}

static void play(PDSynth* synth, float frequency, float volume, float length)
{
	pd->sound->synth->playNote(synth, frequency, volume, length, 0);
}

void soundInit(PlaydateAPI* playdate)
{
	pd = playdate;
	thump = makeSynth(kWaveformNoise, 0.05f);
	bell = makeSynth(kWaveformSquare, 0.12f);
	chime = makeSynth(kWaveformTriangle, 0.6f);
}

void soundPlayEvents(uint32_t events)
{
	if (events & (EVENT_LAUNCH | EVENT_EJECT))
		play(thump, 700.0f, 0.5f, 0.12f);
	else if (events & EVENT_SLING)
		play(thump, 1200.0f, 0.4f, 0.06f);
	else if (events & EVENT_FLIPPER)
		play(thump, 300.0f, 0.35f, 0.04f);
	else if (events & EVENT_WALL)
		play(thump, 180.0f, 0.12f, 0.03f);

	if (events & EVENT_BUMPER)
		play(bell, 660.0f, 0.3f, 0.1f);
	else if (events & EVENT_TARGET)
		play(bell, 990.0f, 0.3f, 0.12f);
	else if (events & EVENT_SPINNER)
		play(bell, 1500.0f, 0.12f, 0.02f);

	if (events & EVENT_JACKPOT)
		play(chime, 1568.0f, 0.6f, 0.9f);
	else if (events & EVENT_BONUS)
		play(chime, 1175.0f, 0.5f, 0.6f);
	else if (events & EVENT_SAUCER)
		play(chime, 523.0f, 0.5f, 0.5f);
	else if (events & EVENT_ROLLOVER)
		play(chime, 880.0f, 0.5f, 0.3f);
	else if (events & EVENT_DRAIN)
		play(chime, 131.0f, 0.6f, 0.7f);
}
