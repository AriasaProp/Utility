#include "math/color.h"

//#define CLAMP(A, X, B) fmax((A), fmin((X), (B)))

rgbu color_rgbftou(const rgbf x) { return CLIT(rgbu){ CLAMP(0, x.r * 0xff, 0xff), CLAMP(0, x.g * 0xff, 0xff), CLAMP(0, x.b * 0xff, 0xff) }; }
rgbau color_rgbaftou(const rgbaf x) { return CLIT(rgbau){ CLAMP(0, x.r * 0xff, 0xff), CLAMP(0, x.g * 0xff, 0xff), CLAMP(0, x.b * 0xff, 0xff), CLAMP(0, x.a * 0xff, 0xff) }; }
rgbf color_rgbutof(const rgbu x) { return CLIT(rgbf){ CLAMP(0, x.r * 3.90625e-3f, 1.f), CLAMP(0, x.g * 3.90625e-3f, 1.f), CLAMP(0, x.b * 3.90625e-3f, 1.f) }; }
rgbaf color_rgbautof(const rgbau x) { return CLIT(rgbaf){ CLAMP(0, x.r * 3.90625e-3f, 1.f), CLAMP(0, x.g * 3.90625e-3f, 1.f), CLAMP(0, x.b * 3.90625e-3f, 1.f), CLAMP(0, x.a * 3.90625e-3f, 1.f) }; }

hsvf color_rgbftohsvf(const rgbf x) {
  hsvf ret = {0};
  if (x.r > x.g && x.r > x.b) {
    ret.v = x.r;
    ret.h = x.g - x.b;
  } else if (x.g > x.r && x.g > x.b) {
    ret.v = x.g;
    ret.h = x.b - x.r;
  } else {
    ret.v = x.b;
    ret.h = x.r - x.g;
  }
  float c = fmin(x.r, fmin(x.g, x.b));
  ret.s = (ret.v != 0.0f) * (1.f - c / ret.v);
  ret.h *= 60.0f / (ret.v - c);
  return ret;
}
hslf color_rgbftohslf(const rgbf x) { return CLIT(hslf){0}; }
rgbf color_hsvftorgbf(const hsvf x) {
  float d = fmodf(x.h/60.f ,6.f);
  return CLIT(rgbf){
    .r = x.v * CLAMP(x.s, fabs(d - 3.f) - 1.f,1.f),
    .g = x.v * CLAMP(x.s, 2.f - fabs(d - 2.f),1.f),
    .b = x.v * CLAMP(x.s, 2.f - fabs(d - 4.f),1.f),
  };
}
hslf color_hsvftohslf(const hsvf x) { return CLIT(hslf){0}; }
rgbf color_hslftorgbf(const hslf x) { return CLIT(rgbf){0}; }
hsvf color_hslftohsvf(const hslf x) { return CLIT(hsvf){0}; }

hsvaf color_rgbaftohsvaf(const rgbaf x) {
  hsvaf ret = {0};
  if (x.r > x.g && x.r > x.b) {
    ret.v = x.r;
    ret.h = x.g - x.b;
  } else if (x.g > x.r && x.g > x.b) {
    ret.v = x.g;
    ret.h = x.b - x.r;
  } else {
    ret.v = x.b;
    ret.h = x.r - x.g;
  }
  float c = fmin(x.r, fmin(x.g, x.b));
  ret.s = (ret.v != 0.0f) * (1.f - c / ret.v);
  ret.h *= 60.0f / (ret.v - c);
  ret.a = x.a;
  return ret;
}
hslaf color_rgbaftohslaf(const rgbaf x) { return CLIT(hslaf){0}; }
rgbaf color_hsvaftorgbaf(const hsvaf x) {
  float d = fmodf(x.h/60.f ,6.f);
  return CLIT(rgbaf){
    .r = x.v * CLAMP(x.s, fabs(d - 3.f) - 1.f,1.f),
    .g = x.v * CLAMP(x.s, 2.f - fabs(d - 2.f),1.f),
    .b = x.v * CLAMP(x.s, 2.f - fabs(d - 4.f),1.f),
    .a = x.a,
  };
}
hslaf color_hsvaftohslaf(const hsvaf x) { return CLIT(hslaf){0}; }
rgbaf color_hslaftorgbaf(const hslaf x) { return CLIT(rgbaf){0}; }
hsvaf color_hslaftohsvaf(const hslaf x) { return CLIT(hsvaf){0}; }
