#include "MusicPlayer.h"

static const uint8_t GAP_PERCENT        = 12;  // silence at the end of each note, so repeats are heard
static const unsigned long VIBRATO_MS   = 35;  // time between pitch wobbles
static const uint8_t VIBRATO_PERCENT    = 3;

static int pin = -1;
static const Tune* tune = nullptr;
static bool looping = false;
static uint8_t noteIndex = 0;            // current note
static unsigned long noteStart = 0;  // when the current note began (scheduled, not measured)
static bool gapStarted = false;
static unsigned long lastVibrato = 0;
static bool vibratoUp = false;
static unsigned long effectUntil = 0;
static bool effectActive = false;

static unsigned long noteMs(const Note& n) { return (unsigned long)n.units * tune->unitMs; }

static void sound(uint16_t freq) {
  if (freq == 0) noTone(pin);
  else tone(pin, freq);
}

static void startNote(unsigned long now) {
  const Note& n = tune->notes[noteIndex];
  gapStarted = false;
  lastVibrato = now;
  vibratoUp = false;
  if (!effectActive) sound(n.freq);
}

static void startTune(const Tune& t, bool loop, unsigned long now) {
  tune = &t;
  looping = loop;
  noteIndex = 0;
  noteStart = now;
  startNote(now);
}

void musicBegin(int buzzerPin) { pin = buzzerPin; }
void musicPlayLoop(const Tune& t) { startTune(t, true, millis()); }
void musicPlayOnce(const Tune& t) { startTune(t, false, millis()); }
bool musicIsPlaying() { return tune != nullptr; }

void musicStop() {
  tune = nullptr;
  effectActive = false;
  if (pin >= 0) noTone(pin);
}

void musicEffect(uint16_t freq, uint16_t ms) {
  if (pin < 0) return;
  tone(pin, freq);
  effectActive = true;
  effectUntil = millis() + ms;
}

void musicUpdate(unsigned long now) {
  if (pin < 0) return;

  if (effectActive && (long)(now - effectUntil) >= 0) {
    effectActive = false;
    // Back to the tune: resume the current note if it is still sounding
    if (tune && !gapStarted) sound(tune->notes[noteIndex].freq);
    else noTone(pin);
  }
  if (!tune) return;

  // Move to the next note when this one's time is up. Keeping time from the
  // scheduled start (not "now") stops the tempo drifting when a frame runs late.
  const Note* n = &tune->notes[noteIndex];
  while (now - noteStart >= noteMs(*n)) {
    noteStart += noteMs(*n);
    noteIndex++;
    if (noteIndex >= tune->length) {
      if (!looping) { musicStop(); return; }
      noteIndex = 0;
    }
    n = &tune->notes[noteIndex];
    startNote(now);
  }

  if (effectActive || n->freq == 0) return;

  unsigned long elapsed = now - noteStart;
  if (!(n->flags & NOTE_LEGATO) && !gapStarted &&
      elapsed >= noteMs(*n) * (100 - GAP_PERCENT) / 100) {
    gapStarted = true;
    noTone(pin);
  }
  if ((n->flags & NOTE_VIBRATO) && !gapStarted && now - lastVibrato >= VIBRATO_MS) {
    lastVibrato = now;
    vibratoUp = !vibratoUp;
    long shift = (long)n->freq * VIBRATO_PERCENT / 100;
    sound(vibratoUp ? n->freq + shift : n->freq - shift);
  }
}
