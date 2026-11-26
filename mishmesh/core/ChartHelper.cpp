#include <mishmesh/core/ChartHelper.h>
#include <helpers/ui/DisplayDriver.h>

namespace mishmesh {

int renderMetricChart(Canvas& c, int x, int y, int w, int h, const MetricChart& d) {
  int capH = c.lineHeight(fontCaption());
  int nh   = c.fontHeight(fontNum());

  int mn = d.mn, mx = d.mx;
  int cur = d.getVal(d.ctx, d.n - 1);
  if (mn == 0) mn = cur;
  if (mx == 0) mx = cur;
  if (cur < mn) mn = cur;
  if (cur > mx) mx = cur;

  char num[12];
  if (d.numDiv > 1)
    snprintf(num, sizeof(num), "%d.%02d", cur / d.numDiv,
             (cur % d.numDiv) / (d.numDiv / 10));
  else
    snprintf(num, sizeof(num), "%d", cur);

  c.drawText(fontNum(), x + 3, y + 1, num, DisplayDriver::LIGHT);
  int nw = c.textWidth(fontNum(), num);
  int ux = x + 3 + nw + 1;
  c.drawText(fontBody(), ux, y + 1 + nh - c.fontHeight(fontBody()), d.unit, DisplayDriver::LIGHT);
  int uw = c.textWidth(fontBody(), d.unit);

  int range = mx - mn;
  if (range < 1) range = 1;
  const int GW = 30, GH = 6;
  int gx0 = ux + uw + 4;
  int gy0 = y + 1 + (nh - GH) / 2;
  c.drawRect(gx0, gy0, GW, GH, DisplayDriver::LIGHT);
  int fillW = (GW - 2) * (cur - mn) / range;
  if (fillW > 0) c.fillRect(gx0 + 1, gy0 + 1, fillW, GH - 2, DisplayDriver::LIGHT);

  int chartY = y + nh + 2;
  int chartH = y + h - chartY - capH - 2;
  if (chartH < 4) chartH = 4;
  int baseline = chartY + chartH;
  int graphTop = chartY;
  int graphH = baseline - graphTop;
  if (graphH < 4) graphH = 4;

  int32_t lo = mn, hi = mx;
  if (hi - lo < 1) hi = lo + 1;
  int chartW = w - 6;
  int bw = chartW / d.n;
  if (bw < 1) bw = 1;
  int dw = bw > 1 ? bw - 1 : 1;
  int spanW = bw * d.n;
  int remainder = chartW - bw * d.n;

  for (int i = 0; i < d.n; i++) {
    int v = d.getVal(d.ctx, i);
    if (v == 0) continue;
    int bh = (int)((int32_t)(v - lo) * graphH / (hi - lo));
    if (bh > graphH) bh = graphH;
    if (bh < 0) bh = 0;
    int bx = x + 3 + i * bw;
    int thisDw = dw + (i == d.n - 1 ? remainder : 0);
    if (thisDw < 1) thisDw = 1;
    if (bh > 0) c.fillRect(bx, baseline - bh, thisDw, bh, DisplayDriver::LIGHT);
  }

  int ay = baseline - (int)((int32_t)(d.avg - lo) * graphH / (hi - lo));
  if (ay < graphTop) ay = graphTop;
  c.fillStipple(x + 3, ay, spanW, 1, DisplayDriver::LIGHT);
  c.fillRect(x + 3, baseline + 1, spanW, 1, DisplayDriver::LIGHT);

  char line[32];
  if (d.numDiv > 1)
    snprintf(line, sizeof(line), "min %d.%02d  max %d.%02d  avg %d.%02d",
             mn / d.numDiv, (mn % d.numDiv) / (d.numDiv / 10),
             mx / d.numDiv, (mx % d.numDiv) / (d.numDiv / 10),
             d.avg / d.numDiv, (d.avg % d.numDiv) / (d.numDiv / 10));
  else
    snprintf(line, sizeof(line), "min %d  max %d  avg %d", mn, mx, d.avg);

  c.drawText(fontCaption(), x + 3, y + h - capH, d.caption, DisplayDriver::LIGHT);
  c.drawText(fontCaption(), x + w, y + h - capH, line, DisplayDriver::LIGHT, TextAlign::Right);

  return baseline + 2;
}

}  // namespace mishmesh