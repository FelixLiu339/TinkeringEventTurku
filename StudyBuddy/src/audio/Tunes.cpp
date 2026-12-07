#include "Tunes.h"

// Note frequencies in Hz. The Sensor Kit buzzer is quiet below ~250 Hz,
// so everything sits from D4 upwards.
enum : uint16_t {
  REST = 0,
  NOTE_CS4 = 277, NOTE_D4 = 294, NOTE_E4 = 330, NOTE_F4 = 349, NOTE_FS4 = 370,
  NOTE_G4 = 392, NOTE_GS4 = 415, NOTE_A4 = 440, NOTE_BB4 = 466, NOTE_C5 = 523,
  NOTE_CS5 = 554, NOTE_D5 = 587, NOTE_E5 = 659, NOTE_F5 = 698, NOTE_G5 = 784,
  NOTE_A5 = 880,
};

// ---------------- Battle theme: 150 BPM, 1 unit = a sixteenth note, 16 units per bar ----------------
static const Note BATTLE_NOTES[] = {
  // Bar 1: war drums on D, with a turn back to D at the end
  {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1}, {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1},
  {NOTE_F4, 2}, {NOTE_D4, 2}, {NOTE_E4, 2}, {NOTE_CS4, 2},
  // Bar 2: same drums, rising answer
  {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1}, {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1},
  {NOTE_BB4, 2}, {NOTE_A4, 2}, {NOTE_G4, 2}, {NOTE_A4, 2},
  // Bar 3
  {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1}, {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1},
  {NOTE_F4, 2}, {NOTE_D4, 2}, {NOTE_E4, 2}, {NOTE_CS4, 2},
  // Bar 4: climb into the melody
  {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1}, {NOTE_D4, 2}, {NOTE_D4, 1}, {NOTE_D4, 1},
  {NOTE_F4, 2}, {NOTE_G4, 2}, {NOTE_A4, 4, NOTE_LEGATO},
  // Bar 5: melody
  {NOTE_D5, 6}, {NOTE_A4, 2}, {NOTE_F5, 4}, {NOTE_E5, 4},
  // Bar 6
  {NOTE_D5, 2}, {NOTE_C5, 2}, {NOTE_BB4, 4}, {NOTE_A4, 6}, {REST, 2},
  // Bar 7
  {NOTE_D5, 6}, {NOTE_A4, 2}, {NOTE_F5, 4}, {NOTE_G5, 4},
  // Bar 8: peak, then the leading note pulls back to D for the next loop
  {NOTE_A5, 4}, {NOTE_G5, 2}, {NOTE_F5, 2}, {NOTE_E5, 4}, {NOTE_CS5, 4},
};

const Tune BATTLE_THEME = {
  BATTLE_NOTES, sizeof(BATTLE_NOTES) / sizeof(BATTLE_NOTES[0]),
  100,  // 150 beats per minute: a beat is 400 ms, a sixteenth 100 ms
};

// ---------------- Lose jingle: 1 unit = 50 ms ----------------
static const Note LOSE_NOTES[] = {
  {NOTE_A4, 5}, {REST, 1},
  {NOTE_GS4, 5}, {REST, 1},
  {NOTE_G4, 5}, {REST, 1},
  {NOTE_FS4, 16, NOTE_VIBRATO | NOTE_LEGATO},
};

const Tune LOSE_JINGLE = {
  LOSE_NOTES, sizeof(LOSE_NOTES) / sizeof(LOSE_NOTES[0]),
  50,
};
