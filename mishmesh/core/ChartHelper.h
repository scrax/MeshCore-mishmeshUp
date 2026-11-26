#pragma once
#include <mishmesh/core/Canvas.h>
#include <mishmesh/core/Metrics.h>
#include <mishmesh/text/Fonts.h>
#include <stdio.h>

namespace mishmesh {

struct MetricChart {
  int   n;
  int   (*getVal)(void*, int);
  void* ctx;
  int   mn, mx, avg;
  const char* unit;
  const char* caption;
  int   numDiv;
};

int renderMetricChart(Canvas& c, int x, int y, int w, int h, const MetricChart& d);

}  // namespace mishmesh