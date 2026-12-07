#include "DinoGame.h"
#include "Arduino_SensorKit.h"  // the shared Oled object (U8x8: 16x8 grid of 8x8 tiles)
#include "src/audio/MusicPlayer.h"
#include "src/audio/Tunes.h"

// ================= Screen layout =================
// The OLED is 128x64. Text rows 0-1 (top 16 px) show the score and hints.
// The game is drawn into an off-screen buffer covering text rows 2-7 (48 px tall)
// and sent to the display as 8x8 tiles once per frame.
static const int SCREEN_W     = 128;
static const int GAME_PAGES   = 6;   // 8-pixel rows used by the game
static const int GAME_TOP_ROW = 2;   // first text row of the game area
static const int GAME_H       = GAME_PAGES * 8;
static const int GROUND_Y     = 43;  // ground line, in game-area pixels

// 1 bit per pixel. Each byte is a vertical strip of 8 pixels (bit 0 = top),
// which is the tile format U8x8's drawTile() expects.
static uint8_t frameBuf[GAME_PAGES][SCREEN_W];

// ================= Timing and physics (pixels and frames) =================
static const unsigned long FRAME_MS        = 33;   // ~30 frames per second
static const float GRAVITY                 = 0.7f;
static const float JUMP_SPEED              = -6.2f; // ~24 px high, ~0.6 s in the air
static const float START_SPEED             = 3.5f;  // scroll speed, px per frame
static const float MAX_SPEED               = 6.0f;
static const unsigned long JUMP_BUFFER_MS  = 150;   // a press just before landing still jumps
static const unsigned long OVER_INPUT_DELAY_MS = 500; // ignore the button right after a crash

// ================= Sprites ('#' = pixel on, bottom row stands on the ground) =================
static const int DINO_X = 10;
static const int DINO_W = 14;
static const int DINO_H = 12;

static const char* const DINO_RUN_A[DINO_H] = {
  "..........###.",
  ".........##.##",
  ".........#####",
  ".........##...",
  "........##....",
  "........##....",
  "...######.....",
  "..#########...",
  ".###########..",
  "##.########...",
  "#...##...##...",
  "....##....##..",
};

static const char* const DINO_RUN_B[DINO_H] = {
  "..........###.",
  ".........##.##",
  ".........#####",
  ".........##...",
  "........##....",
  "........##....",
  "...######.....",
  "..#########...",
  ".###########..",
  "##.########...",
  "#....##.##....",
  ".....##..##...",
};

static const char* const ROCK_SMALL[] = {
  "..###..",
  ".#####.",
  "##.####",
  "#######",
  "#######",
};

static const char* const ROCK_TALL[] = {
  "..##..",
  "..##..",
  ".####.",
  ".####.",
  ".##.#.",
  "######",
  "######",
  "###.##",
  "######",
  "######",
};

static const char* const ROCK_PAIR[] = {
  "...##........",
  "..####...###.",
  ".######.#####",
  "#######.##.##",
  "#############",
  "#############",
};

struct Sprite {
  int w, h;
  const char* const* rows;
};

static const Sprite ROCKS[] = {
  {7, 5, ROCK_SMALL},
  {6, 10, ROCK_TALL},
  {13, 6, ROCK_PAIR},
};
static const int ROCK_KINDS = sizeof(ROCKS) / sizeof(ROCKS[0]);

// ================= Game state =================
enum Phase { PHASE_READY, PHASE_RUNNING, PHASE_OVER };

struct Obstacle {
  bool active;
  int kind;   // index into ROCKS
  float x;
};
static const int MAX_OBSTACLES = 3;

static Phase phase = PHASE_READY;

static float dinoY;           // top of the dino sprite
static float dinoV;           // vertical speed (negative = up)
static bool onGround;
static bool jumpQueued;
static unsigned long jumpPressedAt;

static float speed;
static float distance;        // total pixels scrolled this run
static float sinceSpawn;      // pixels scrolled since the last rock appeared
static float nextGap;         // pixels until the next rock appears
static Obstacle obstacles[MAX_OBSTACLES];

static unsigned int score;
static unsigned int hiScore = 0;  // kept until power-off
static unsigned long lastFrameMs;
static unsigned long overSinceMs;
static bool overArmed;            // a fresh press started after the crash

// ================= Drawing =================

static void setPixel(int x, int y) {
  if (x < 0 || x >= SCREEN_W || y < 0 || y >= GAME_H) return;
  frameBuf[y >> 3][x] |= (uint8_t)(1 << (y & 7));
}

static void drawSprite(int x, int y, const char* const* rows, int w, int h) {
  for (int r = 0; r < h; r++) {
    for (int c = 0; c < w; c++) {
      if (rows[r][c] == '#') setPixel(x + c, y + r);
    }
  }
}

static void drawGround() {
  int scroll = (int)distance;
  for (int x = 0; x < SCREEN_W; x++) {
    setPixel(x, GROUND_Y);
    int p = x + scroll;  // pebbles scroll with the world
    if (p % 23 == 0) setPixel(x, GROUND_Y + 2);
    if (p % 41 == 7 || p % 41 == 8) setPixel(x, GROUND_Y + 3);
  }
}

static const char* const* dinoFrame() {
  if (!onGround || phase != PHASE_RUNNING) return DINO_RUN_A;
  return ((int)(distance / 6) % 2) ? DINO_RUN_B : DINO_RUN_A;  // alternate legs while running
}

static void render() {
  memset(frameBuf, 0, sizeof(frameBuf));
  drawGround();
  for (int i = 0; i < MAX_OBSTACLES; i++) {
    if (!obstacles[i].active) continue;
    const Sprite& s = ROCKS[obstacles[i].kind];
    drawSprite((int)obstacles[i].x, GROUND_Y - s.h, s.rows, s.w, s.h);
  }
  drawSprite(DINO_X, (int)dinoY, dinoFrame(), DINO_W, DINO_H);

  for (int page = 0; page < GAME_PAGES; page++) {
    Oled.drawTile(0, GAME_TOP_ROW + page, SCREEN_W / 8, frameBuf[page]);
  }
}

static void drawScoreLine() {
  char line[17];
  snprintf(line, sizeof(line), "HI %05u   %05u", hiScore, score);
  Oled.drawString(0, 0, line);
}

static void drawHint(const char* text16) {  // exactly 16 characters, padded with spaces
  Oled.drawString(0, 1, text16);
}

// ================= Game logic =================

static void resetRun() {
  dinoY = GROUND_Y - DINO_H;
  dinoV = 0;
  onGround = true;
  jumpQueued = false;
  speed = START_SPEED;
  distance = 0;
  sinceSpawn = 0;
  nextGap = 60;  // short run-up before the first rock
  score = 0;
  for (int i = 0; i < MAX_OBSTACLES; i++) obstacles[i].active = false;
}

static void startRunning(unsigned long now) {
  phase = PHASE_RUNNING;
  lastFrameMs = now;
  musicPlayLoop(BATTLE_THEME);  // battle music while running
  drawHint("                ");
}

static void spawnObstacle() {
  for (int i = 0; i < MAX_OBSTACLES; i++) {
    if (!obstacles[i].active) {
      obstacles[i].active = true;
      obstacles[i].kind = random(ROCK_KINDS);
      obstacles[i].x = SCREEN_W;
      break;
    }
  }
  // Leave enough room to land and jump again at the current speed, plus some randomness.
  nextGap = speed * 22 + 24 + random(0, 70);
}

// Pixel-perfect check: does any lit dino pixel overlap a lit rock pixel?
static bool hitsObstacle() {
  const char* const* dino = dinoFrame();
  int dy = (int)dinoY;
  for (int i = 0; i < MAX_OBSTACLES; i++) {
    if (!obstacles[i].active) continue;
    const Sprite& s = ROCKS[obstacles[i].kind];
    int ox = (int)obstacles[i].x;
    int oy = GROUND_Y - s.h;
    if (ox > DINO_X + DINO_W || ox + s.w < DINO_X) continue;  // not even close
    for (int r = 0; r < DINO_H; r++) {
      for (int c = 0; c < DINO_W; c++) {
        if (dino[r][c] != '#') continue;
        int rx = DINO_X + c - ox;
        int ry = dy + r - oy;
        if (rx >= 0 && rx < s.w && ry >= 0 && ry < s.h && s.rows[ry][rx] == '#') return true;
      }
    }
  }
  return false;
}

static void gameOver(unsigned long now) {
  phase = PHASE_OVER;
  overSinceMs = now;
  overArmed = false;
  musicPlayOnce(LOSE_JINGLE);  // the battle music stops; the lose sound plays
  if (score > hiScore) hiScore = score;
  drawScoreLine();
  Oled.setInverseFont(1);
  Oled.drawString(2, 3, " GAME  OVER ");
  Oled.setInverseFont(0);
  drawHint("[OK]Retry [H]Esc");
}

static void stepFrame(unsigned long now) {
  // Jump (a press shortly before landing is remembered)
  if (jumpQueued) {
    if (onGround) {
      dinoV = JUMP_SPEED;
      onGround = false;
      jumpQueued = false;
      musicEffect(1200, 15);
    } else if (now - jumpPressedAt > JUMP_BUFFER_MS) {
      jumpQueued = false;
    }
  }

  // Gravity
  if (!onGround) {
    dinoV += GRAVITY;
    dinoY += dinoV;
    if (dinoY >= GROUND_Y - DINO_H) {
      dinoY = GROUND_Y - DINO_H;
      dinoV = 0;
      onGround = true;
    }
  }

  // Scroll the world
  distance += speed;
  sinceSpawn += speed;
  for (int i = 0; i < MAX_OBSTACLES; i++) {
    if (!obstacles[i].active) continue;
    obstacles[i].x -= speed;
    if (obstacles[i].x + ROCKS[obstacles[i].kind].w < 0) obstacles[i].active = false;
  }
  if (sinceSpawn >= nextGap) {
    sinceSpawn = 0;
    spawnObstacle();
  }

  // Score and difficulty
  unsigned int newScore = (unsigned int)(distance / 8);
  if (newScore / 100 > score / 100) musicEffect(1800, 30);  // beep every 100 points
  if (newScore != score) {
    score = newScore;
    drawScoreLine();
  }
  speed = min(MAX_SPEED, START_SPEED + score / 300.0f);

  bool crashed = hitsObstacle();
  render();
  if (crashed) gameOver(now);
}

// ================= Public interface =================

void dinoStart(int buzzerPin) {
  musicBegin(buzzerPin);
  musicStop();
  randomSeed(micros());
  resetRun();
  phase = PHASE_READY;
  Oled.clearDisplay();
  drawScoreLine();
  drawHint("[OK]Play [H]Esc ");
  render();
}

DinoResult dinoUpdate(unsigned long now, int btnEvent) {
  musicUpdate(now);

  switch (phase) {
    case PHASE_READY:
      if (btnEvent == 1) {          // short press: start running
        startRunning(now);
      } else if (btnEvent == 2) {   // long press: back to the menu
        musicStop();
        return DINO_EXIT;
      }
      break;

    case PHASE_RUNNING:
      if (btnEvent == 3) {          // jump the moment the button goes down
        jumpQueued = true;
        jumpPressedAt = now;
      }
      if (now - lastFrameMs >= FRAME_MS) {
        lastFrameMs = now;
        stepFrame(now);
      }
      break;

    case PHASE_OVER:
      if (now - overSinceMs < OVER_INPUT_DELAY_MS) break;
      // Only react to a press that started after the crash, so the jump
      // that was held down while crashing doesn't restart the game instantly.
      if (btnEvent == 3) overArmed = true;
      if (overArmed && btnEvent == 1) {          // short press: play again
        resetRun();
        Oled.clearDisplay();
        drawScoreLine();
        startRunning(now);
        render();
      } else if (overArmed && btnEvent == 2) {   // long press: back to the menu
        musicStop();
        return DINO_EXIT;
      }
      break;
  }
  return DINO_PLAYING;
}
