#include <mishmesh/applets/AboutApplet.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/text/Fonts.h>
#include <mishmesh/Version.h>
#include <mishmesh/applets/onboarding_logo.h>
#include <stdio.h>
#include <string.h>

#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION "unknown"
#endif

#ifndef MISHMESHUP_VERSION
#define MISHMESHUP_VERSION "unknown"
#endif

namespace mishmesh {

void AboutApplet::begin(AppletContext& ctx) {
  _app = ctx.app;
  _qr.build("https://ko-fi.com/burak_can");
}

int AboutApplet::renderBody(Canvas& c, int x, int y, int w, int h) {
  // QR on the left
  const int side = (w < h) ? w : h;
  if (_qr.valid())
    _qr.draw(c, x, y, side, side);
  else
    c.drawTextCentered(fontBody(), x, y, side, side, "QR", DisplayDriver::LIGHT);

  // Text on the right
  const int tx = x + side + 1;
  const int tw = w - side - 2;
  if (tw < 10) return 1000;

  Canvas r = c.region(tx, y, tw, h);
  const Font* f = fontCaption();
  int lh = r.lineHeight(f);

  // Text lines
  char ver0[24], ver1[24], ver2[24];
  snprintf(ver0, sizeof(ver0), "MeshCore: %s", FIRMWARE_VERSION);
  snprintf(ver1, sizeof(ver1), "mishmesh: %s", MISHMESH_VERSION);
  snprintf(ver2, sizeof(ver2), "Edo:v2 mmUp:%s" , MISHMESHUP_VERSION);

  const char* lines[] = {
    "Support developer:",
    "ko-fi.com/burak_can",
    ver0, ver1, ver2
  };
  const int nLines = 5;

  // Logo at top
  int ly = 1;
  int lx = (tw > MISHMESH_LOGO_W) ? (tw - MISHMESH_LOGO_W) / 2 : 0;
  r.drawXbm(lx, ly, MISHMESH_LOGO, MISHMESH_LOGO_W, MISHMESH_LOGO_H, DisplayDriver::LIGHT);

  // Text: centered vertically below logo, left-aligned
  int textH = nLines * lh;
  int belowLogo = h - (MISHMESH_LOGO_H + 3);
  ly = MISHMESH_LOGO_H + 3 + (belowLogo - textH) / 2;
  if (ly < MISHMESH_LOGO_H + 3) ly = MISHMESH_LOGO_H + 3;

  for (int i = 0; i < nLines; i++) {
    r.drawText(f, 0, ly, lines[i], DisplayDriver::LIGHT);   // ← 0 invece di 2
    ly += lh;
  }

  return 1000;
}

bool AboutApplet::onInput(InputEvent ev) {
  return false;   // Back bubbles
}

AboutApplet& aboutApplet() {
  static AboutApplet s;
  return s;
}

}  // namespace mishmesh   