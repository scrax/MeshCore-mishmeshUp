#pragma once

#include <mishmesh/core/Applet.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/text/Fonts.h>
#include <mishmesh/core/AppletHost.h>

namespace mishmesh {

class DinoApplet : public Applet {
public:
  DinoApplet() : Applet("Dino") {}
  void onStart(AppletContext& ctx) override;
  int  onRender(Canvas& c) override;
  bool onInput(InputEvent ev) override;

private:
  AppletHost* _host = nullptr;
  bool _running = false;
  bool _gameOver = false;
  bool _started = false;

  // Physics
  float _dinoY = 0;
  float _vy = 0;
  bool _jumping = false;
  bool _onGround = true;

  // Obstacles
  float _obsX = 200;
  int _obsType = 0;  // 0=small cactus, 1=large cactus
  float _nextSpawn = 0;

  // Game
  int _score = 0;
  int _highScore = 0;
  int _speed = 2;  // pixels per frame
  int _frame = 0;
  int _animFrame = 0;
  uint32_t _lastTick = 0;

  void reset();
  void update();
  void drawSprite(Canvas& c, int x, int y, const uint16_t* bmp, int w, int h);
};

DinoApplet& dinoApplet();

}  // namespace mishmesh   