// Non-blocking tune player for the Sensor Kit buzzer (one note at a time).
// Start a tune, then call musicUpdate() often; it changes notes on schedule
// without delay(), so the game keeps running while music plays.
#pragma once

#include <Arduino.h>

struct Note {
  uint16_t freq;   // Hz; 0 = rest
  uint8_t  units;  // length in the tune's time units
  uint8_t  flags = 0;  // NOTE_* below (optional)
};

static const uint8_t NOTE_LEGATO  = 1;  // no short gap before the next note
static const uint8_t NOTE_VIBRATO = 2;  // wobble the pitch (good for sad endings)

struct Tune {
  const Note* notes;
  uint8_t length;    // number of notes
  uint16_t unitMs;   // how long one time unit lasts
};

void musicBegin(int buzzerPin);
void musicPlayLoop(const Tune& tune);  // repeat until stopped
void musicPlayOnce(const Tune& tune);  // play to the end, then go quiet
void musicStop();
bool musicIsPlaying();

// A short sound effect over the music (e.g. a jump). The tune keeps time and
// carries on when the effect ends.
void musicEffect(uint16_t freq, uint16_t ms);

// Call on every loop() pass while music may be playing.
void musicUpdate(unsigned long now);
