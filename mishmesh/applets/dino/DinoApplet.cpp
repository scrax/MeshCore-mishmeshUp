#include <Arduino.h>
#include <mishmesh/applets/dino/DinoApplet.h>
#include <mishmesh/core/ContactFormat.h>
#include <stdio.h>
#include <stdlib.h>

namespace mishmesh {

// --- Sprites (1 bit per pixel, 1=on, MSB left) ---

// Dino running frame 1: 12w x 14h
static const uint16_t DINO_RUN1[] = {
  0b001111111000,
  0b001111111100,
  0b001111111100,
  0b001111111000,
  0b001111110000,
  0b001111111100,
  0b001111111110,
  0b001111111111,
  0b001111111111,
  0b001111111110,
  0b001111111100,
  0b000000110000,
  0b000001100000,
  0b000011000000,
};

// Dino running frame 2: 12w x 14h
static const uint16_t DINO_RUN2[] = {
  0b001111111000,
  0b001111111100,
  0b001111111100,
  0b001111111000,
  0b001111110000,
  0b001111111100,
  0b001111111110,
  0b001111111111,
  0b001111111111,
  0b001111111110,
  0b001111111100,
  0b000000000000,
  0b000000011000,
  0b000000110000,
};

// Dino jumping: 12w x 14h
static const uint16_t DINO_JUMP[] = {
  0b001111111000,
  0b001111111100,
  0b001111111100,
  0b001111111000,
  0b001111110000,
  0b001111111100,
  0b001111111110,
  0b001111111111,
  0b001111111111,
  0b001111111110,
  0b001111111100,
  0b000000000000,
  0b000000000000,
  0b000000000000,
};

// Cactus small: 8w x 14h
static const uint16_t CACTUS_S[] = {
  0b00011000,
  0b00011000,
  0b00011000,
  0b00011000,
  0b01111100,
  0b01111100,
  0b00011000,
  0b00011000,
  0b00011000,
  0b01111100,
  0b01111100,
  0b00011000,
  0b00011000,
  0b00011000,
};

// Cactus large: 12w x 18h
static const uint16_t CACTUS_L[] = {
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b001111001100,
  0b001111001100,
  0b001111111100,
  0b001111001100,
  0b001111001100,
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b000011000000,
  0b000011000000,
};

// --- Constants ---
static const int DINO_X = 10;
static const int GROUND_Y = 50;  // y of ground line
static const int DINO_W = 12;
static const int DINO_H = 14;
static const float GRAVITY = 0.5f;
static const float JUMP_VEL = -5.5f;
static const int FRAME_MS = 30;  // ~33fps

void DinoApplet::reset() {
  _dinoY = GROUND_Y - DINO_H;
  _vy = 0;
  _jumping = false;
  _onGround = true;
  _obsX = 140;
  _obsType = 0;
  _nextSpawn = 60 + (int)(rand() % 40);
  _score = 0;
  _speed = 2;
  _frame = 0;
  _gameOver = false;
  _started = true;
}

void DinoApplet::onStart(AppletContext& ctx) {
  _host = ctx.host;
  _running = true;
  _gameOver = false;
  _started = false;
  _highScore = 0;
  // Load high score from storage if available
  // (uses the same pattern as other applets)
}

void DinoApplet::drawSprite(Canvas& c, int x, int y, const uint16_t* bmp, int w, int h) {
  for (int row = 0; row < h; row++) {
    for (int col = 0; col < w; col++) {
      if (bmp[row] & (0x800 >> col)) {
        c.fillRect(x + col, y + row, 1, 1, DisplayDriver::LIGHT);
      }
    }
  }
}

void DinoApplet::update() {
  if (!_started || _gameOver) return;

  _frame++;

  // Animate legs
  if (_frame % 6 == 0) _animFrame = 1 - _animFrame;

  // Physics
  if (_jumping) {
    _vy += GRAVITY;
    _dinoY += _vy;
    if (_dinoY >= GROUND_Y - DINO_H) {
      _dinoY = GROUND_Y - DINO_H;
      _vy = 0;
      _jumping = false;
      _onGround = true;
    }
  }

  // Move obstacle
  _obsX -= _speed;

  // Spawn next
  _nextSpawn--;
  if (_obsX < -20 || _nextSpawn <= 0) {
    _obsX = 130 + (int)(rand() % 30);
    _obsType = (rand() % 10 < 3) ? 1 : 0;  // 30% large
    _nextSpawn = 50 + (int)(rand() % 50);
  }

  // Speed up
  if (_frame % 200 == 0 && _speed < 5) _speed++;

  // Score
  if (_frame % 4 == 0) {
    _score++;
    if (_score > _highScore) _highScore = _score;
  }

  // Collision (AABB with some forgiveness)
  int obsW = (_obsType == 0) ? 8 : 12;
  int obsH = (_obsType == 0) ? 14 : 18;
  int obsY = GROUND_Y - obsH;
  int pad = 3;  // forgiveness pixels

  int dL = DINO_X + pad;
  int dT = (int)_dinoY + pad;
  int dR = DINO_X + DINO_W - pad;
  int dB = (int)_dinoY + DINO_H - pad;

  int oL = (int)_obsX + pad;
  int oT = obsY + pad;
  int oR = (int)_obsX + obsW - pad;
  int oB = obsY + obsH - pad;

  if (dL < oR && dR > oL && dT < oB && dB > oT) {
    _gameOver = true;
  }
}

int DinoApplet::onRender(Canvas& c) {
  if (!_running) return 1000;

  uint32_t now = millis();
  if (_lastTick == 0) _lastTick = now;
  if (now - _lastTick < FRAME_MS) return FRAME_MS;
  _lastTick = now;

  update();

  // Clear screen (fill with dark)
  c.fillRect(0, 0, c.width(), c.height(), DisplayDriver::DARK);

  if (!_started) {
    // Title screen
    c.drawTextCentered(fontBody(), 0, 20, c.width(), 24, "DINO RUN", DisplayDriver::LIGHT);
    c.drawTextCentered(fontCaption(), 0, 44, c.width(), 12, "OK = Start", DisplayDriver::LIGHT);
    return FRAME_MS;
  }

  // Ground line
  c.fillRect(0, GROUND_Y, c.width(), 1, DisplayDriver::LIGHT);

  // Score
  char buf[16];
  snprintf(buf, sizeof(buf), "%05d", _score);
  c.drawText(fontCaption(), c.width() - 36, 2, buf, DisplayDriver::LIGHT);
  if (_highScore > 0) {
    snprintf(buf, sizeof(buf), "HI %05d", _highScore);
    c.drawText(fontCaption(), c.width() - 36, 12, buf, DisplayDriver::LIGHT);
  }

  // Dino
  const uint16_t* sprite;
  if (_jumping) sprite = DINO_JUMP;
  else sprite = _animFrame ? DINO_RUN2 : DINO_RUN1;
  drawSprite(c, DINO_X, (int)_dinoY, sprite, DINO_W, DINO_H);

  // Obstacle
  if (_obsX < c.width() + 20) {
    if (_obsType == 0) {
      drawSprite(c, (int)_obsX, GROUND_Y - 14, CACTUS_S, 8, 14);
    } else {
      drawSprite(c, (int)_obsX, GROUND_Y - 18, CACTUS_L, 12, 18);
    }
  }

  // Game over
  if (_gameOver) {
    c.drawTextCentered(fontBody(), 0, 20, c.width(), 24, "GAME OVER", DisplayDriver::LIGHT);
    c.drawTextCentered(fontCaption(), 0, 44, c.width(), 12, "OK = Retry  B = Quit", DisplayDriver::LIGHT);
  }

  return FRAME_MS;
}

bool DinoApplet::onInput(InputEvent ev) {
  if (ev == InputEvent::Back) {
    _running = false;
    return false;  // let host pop
  }

  if (ev == InputEvent::Select) {
    if (!_started) {
      reset();
      return true;
    }
    if (_gameOver) {
      reset();
      return true;
    }
    // Jump
    if (_onGround && !_gameOver) {
      _jumping = true;
      _onGround = false;
      _vy = JUMP_VEL;
    }
    return true;
  }

  return true;
}

DinoApplet& dinoApplet() {
  static DinoApplet a;
  return a;
}

MISHMESH_REGISTER_APPLET_ICON(&dinoApplet(), Placement::UtilityMenu, "Dino", 5,
                              (uint16_t)::mishmesh::Icon::Gamepad);

}  // namespace mishmesh   