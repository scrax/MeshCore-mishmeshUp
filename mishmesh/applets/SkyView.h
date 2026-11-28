#pragma once
#include <math.h>
#include <mishmesh/core/GpsSky.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/text/Fonts.h>

namespace mishmesh {
namespace skyview {

inline void dot(Canvas& c, int x, int y) {
  c.fillRect(x, y, 1, 1, DisplayDriver::LIGHT);
}

inline void circle(Canvas& c, int cx, int cy, int r, int step = 1) {
  int x = r, y = 0, err = 1 - r, i = 0;
  while (x >= y) {
    if (i++ % step == 0) {
      dot(c, cx+x, cy+y); dot(c, cx-x, cy+y);
      dot(c, cx+x, cy-y); dot(c, cx-x, cy-y);
      dot(c, cx+y, cy+x); dot(c, cx-y, cy+x);
      dot(c, cx+y, cy-x); dot(c, cx-y, cy-x);
    }
    y++;
    if (err < 0) err += 2*y+1;
    else { x--; err += 2*(y-x)+1; }
  }
}

inline int usedCount(const GpsSky& g) {
  int n = 0;
  for (int i = 0; i < g.count; i++) if (g.used(g.sats[i])) n++;
  return n;
}

// Draws the compass rose + satellites at (cx, cy) with radius r.
inline void drawCompass(Canvas& c, GpsSky& g, int cx, int cy, int r) {
  g.expire();
  circle(c, cx, cy, r);
  circle(c, cx, cy, r/2, 2);
  dot(c, cx, cy);

  int s = r/40; if (s < 1) s = 1;
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i < g.count; i++) {
      const GpsSky::Sat& sat = g.sats[i];
      bool used = g.used(sat);
      if (sat.elev < 0 || sat.azim < 0 || used != (pass==1)) continue;
      float rr = r * (90 - sat.elev) / 90.0f;
      float a = sat.azim * (float)M_PI / 180.0f;
      int x = cx + (int)lroundf(rr * sinf(a));
      int y = cy - (int)lroundf(rr * cosf(a));
      if (used)
        c.fillRect(x-s, y-s, 2*s+1, 2*s+1, DisplayDriver::LIGHT);
      else if (sat.snr >= 0)
        c.drawRect(x-s, y-s, 2*s+1, 2*s+1, DisplayDriver::LIGHT);
      else
        dot(c, x, y);
    }
  }
}

} // namespace skyview
} // namespace mishmesh