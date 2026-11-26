#ifndef _COLOR_MATH_INCLUDED_
#define _COLOR_MATH_INCLUDED_

#include "common.h"

typedef struct { ubyte r, g, b; } rgbu;
typedef struct { float r, g, b; } rgbf;
typedef struct { float h, s, v; } hsvf;
typedef struct { float h, s, l; } hslf;

typedef struct { ubyte r, g, b, a; } rgbau;
typedef struct { float r, g, b, a; } rgbaf;
typedef struct { float h, s, v, a; } hsvaf;
typedef struct { float h, s, l, a; } hslaf;

rgbu  color_rgbftou (const rgbf);
rgbau color_rgbaftou(const rgbaf);
rgbf  color_rgbutof (const rgbu);
rgbaf color_rgbautof(const rgbau);

hsvf color_rgbftohsvf(const rgbf);
hslf color_rgbftohslf(const rgbf);
rgbf color_hsvftorgbf(const hsvf);
hslf color_hsvftohslf(const hsvf);
rgbf color_hslftorgbf(const hslf);
hsvf color_hslftohsvf(const hslf);

hsvaf color_rgbaftohsvaf(const rgbaf);
hslaf color_rgbaftohslaf(const rgbaf);
rgbaf color_hsvaftorgbaf(const hsvaf);
hslaf color_hsvaftohslaf(const hsvaf);
rgbaf color_hslaftorgbaf(const hslaf);
hsvaf color_hslaftohsvaf(const hslaf);


#endif // _COLOR_MATH_INCLUDED_