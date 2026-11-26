/* *****************************************************************************
 * 
 * mathobj.c v0.0.0000
 * 
 * Mathematics object
 *
 *  Matrix Initialize
 *      cols ->
 *  rows 00  01   02   03
 *   |   10  11   12   13
 *   v   20  21   22   23
 *       30  31   32   33
 *
 * 
 * 
 *       
 * *****************************************************************************/

#include "common.h"
#include "math/mathobj.h"

#define EPSILON               1.0e-24f
#define FZ                    (sizeof(float))
#define MAT4S                 4
#define MAT4Z                 16
#define MAT4SB                MAT4S * FZ
#define MAT4ZB                MAT4Z * FZ
#define float__0(x)           (imath_fabs(x) < EPSILON)
#define float__eq(x,y)        float__0((x) - (y))

#define mat4__foreach(i)      for (iter i = 0; i < MAT4Z; ++i)
#define mat4__foreachSide(i)  for (iter i = 0; i <  MAT4S; ++i)
#define mat4__foreach2D(i,j)  for (iter i = 0, j; i < MAT4S; ++i) for(j = 0; j < MAT4S; ++j)


vec2 vec2_add(const vec2 a, const vec2 b) { return CLIT(vec2){a.x + b.x, a.y + b.y}; }
vec3 vec3_add(const vec3 a, const vec3 b) { return CLIT(vec3){a.x + b.x, a.y + b.y, a.z + b.z}; }
vec4 vec4_add(const vec4 a, const vec4 b) { return CLIT(vec4){a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; }
vec2 vec2_sub(const vec2 a, const vec2 b) { return CLIT(vec2){a.x - b.x, a.y - b.y}; }
vec3 vec3_sub(const vec3 a, const vec3 b) { return CLIT(vec3){a.x - b.x, a.y - b.y, a.z - b.z}; }
vec4 vec4_sub(const vec4 a, const vec4 b) { return CLIT(vec4){a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w}; }
vec2 vec2_dif(const vec2 a, const vec2 b) { return CLIT(vec2){imath_fabs(a.x - b.x), imath_fabs(a.y - b.y)}; }
vec3 vec3_dif(const vec3 a, const vec3 b) { return CLIT(vec3){imath_fabs(a.x - b.x), imath_fabs(a.y - b.y), imath_fabs(a.z - b.z)}; }
vec4 vec4_dif(const vec4 a, const vec4 b) { return CLIT(vec4){imath_fabs(a.x - b.x), imath_fabs(a.y - b.y), imath_fabs(a.z - b.z), imath_fabs(a.w - b.w)}; }

vec2 vec2_scl(const vec2 a, const float f) { return CLIT(vec2){a.x * f, a.y * f}; }
vec3 vec3_scl(const vec3 a, const float f) { return CLIT(vec3){a.x * f, a.y * f, a.z * f}; }
vec4 vec4_scl(const vec4 a, const float f) { return CLIT(vec4){a.x * f, a.y * f, a.z * f, a.w * f}; }
vec2 vec2_div(const vec2 a, const float f) { return CLIT(vec2){a.x / f, a.y / f}; }
vec3 vec3_div(const vec3 a, const float f) { return CLIT(vec3){a.x / f, a.y / f, a.z / f}; }
vec4 vec4_div(const vec4 a, const float f) { return CLIT(vec4){a.x / f, a.y / f, a.z / f, a.w / f}; }

vec2 vec2_nor(const vec2 a) { return vec2_div(a, vec2_len(a)); }
vec3 vec3_nor(const vec3 a) { return vec3_div(a, vec3_len(a)); }
vec4 vec4_nor(const vec4 a) { return vec4_div(a, vec4_len(a)); }
vec2 vec2_crs(const vec2 a) { return CLIT(vec2){a.y, a.x}; }
vec3 vec3_crs(const vec3 a, const vec3 b) { return CLIT(vec3){
  a.y * b.z - a.z * b.y,
  a.z * b.x - a.x * b.z,
  a.x * b.y - a.y * b.x,
}; }
vec4 vec4_crs(const vec4 a, const vec4 b, const vec4 c) { return CLIT(vec4) {
  // TODO: just guess
  a.y * b.z * c.w - a.z * b.w * c.y - a.w * b.y * c.z,
  a.z * b.w * c.x - a.w * b.x * c.z - a.x * b.z * c.w,
  a.w * b.x * c.y - a.x * b.y * c.w - a.y * b.w * c.x,
  a.x * b.y * c.z - a.y * b.z * c.x - a.z * b.x * c.y,
}; }

vec3 vec3_prj(const vec3 x, const mat4 m) {
  return CLIT(vec3) {
    .x = m[0] * x.x + m[1] * x.y + m[ 2] * x.z + m[ 3] + m[12],
    .y = m[4] * x.x + m[5] * x.y + m[ 6] * x.z + m[ 7] + m[13],
    .z = m[8] * x.x + m[9] * x.y + m[10] * x.z + m[11] + m[14],
  };
}
vec2 vec2_neg(const vec2 a) { return CLIT(vec2){-a.x, -a.y}; }
vec3 vec3_neg(const vec3 a) { return CLIT(vec3){-a.x, -a.y, -a.z}; }
vec4 vec4_neg(const vec4 a) { return CLIT(vec4){-a.x, -a.y, -a.z, -a.w}; }

float vec2_len(const vec2 a) { return imath_hypot(a.x, a.y); }
float vec3_len(const vec3 a) { return imath_len(CAST(const float*)&a, 3); }
float vec4_len(const vec4 a) { return imath_len(CAST(const float*)&a, 4); }
float vec2_dis(const vec2 a, const vec2 b) { return vec2_len(vec2_dif(a, b)); }
float vec3_dis(const vec3 a, const vec3 b) { return vec3_len(vec3_dif(a, b)); }
float vec4_dis(const vec4 a, const vec4 b) { return vec4_len(vec4_dif(a, b)); }
float vec2_dot(const vec2 a, const vec2 b) { return a.x * b.x + a.y * b.y; }
float vec3_dot(const vec3 a, const vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float vec4_dot(const vec4 a, const vec4 b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
float vec2_rad(const vec2 a, const vec2 b) { return imath_acos(vec2_dot(a,b) / (imath_hypot(a.x, a.y) * imath_hypot(b.x, b.y))); }
// property
vec3 mat4_pos (const mat4 a) { return CLIT(vec3){ .x = -a[12], .y = -a[13], .z = -a[14] }; }
bool mat4_is0(const mat4 a) {
  iter i = 0;
  while (i < MAT4Z && a[i] < EPSILON)
    ++i;
  return i >= MAT4Z;
}
bool mat4_equal(const mat4 a, const mat4 b) {
  iter i = 0;
  while (i < MAT4Z && ((a[i] - b[i]) < EPSILON))
    ++i;
  return i >= MAT4Z;
}
float mat4_det(const mat4 r) {
  float res = 0.0f;
  float pm,mm;
  for (iter i = 1; i < MAT4S; ++i) {
    mm = pm = 1.0f;
    mat4__foreachSide(j) {
      pm *= r[j * MAT4S + ((i - 1 + j) % MAT4S)];
      mm *= r[j * MAT4S + ((MAT4S - i + j) % MAT4S)];
    }
    res += pm;
    res -= mm;
  }
  return res;
}
void vec2_madd(vec2 *a, const vec2 b) { a->x += b.x; a->y += b.y; }
void vec3_madd(vec3 *a, const vec3 b) { a->x += b.x; a->y += b.y; a->z += b.z; }
void vec4_madd(vec4 *a, const vec4 b) { a->x += b.x; a->y += b.y; a->z += b.z; a->w += b.w; }
void vec2_msub(vec2 *a, const vec2 b) { a->x -= b.x; a->y -= b.y; }
void vec3_msub(vec3 *a, const vec3 b) { a->x -= b.x; a->y -= b.y; a->z -= b.z; }
void vec4_msub(vec4 *a, const vec4 b) { a->x -= b.x; a->y -= b.y; a->z -= b.z; a->w -= b.w; }
void vec2_mdif(vec2 *a, const vec2 b) { a->x = imath_fabs(a->x - b.x); a->y = imath_fabs(a->y - b.y); }
void vec3_mdif(vec3 *a, const vec3 b) { a->x = imath_fabs(a->x - b.x); a->y = imath_fabs(a->y - b.y); a->z = imath_fabs(a->z - b.z); }
void vec4_mdif(vec4 *a, const vec4 b) { a->x = imath_fabs(a->x - b.x); a->y = imath_fabs(a->y - b.y); a->z = imath_fabs(a->z - b.z); a->w = imath_fabs(a->w - b.w); }

void vec2_mmul(vec2 *a, const float f) { a->x *= f; a->y *= f; }
void vec3_mmul(vec3 *a, const float f) { a->x *= f; a->y *= f; a->z *= f; }
void vec4_mmul(vec4 *a, const float f) { a->x *= f; a->y *= f; a->z *= f; a->w *= f; }
void vec2_mdiv(vec2 *a, const float f) { a->x /= f; a->y /= f; }
void vec3_mdiv(vec3 *a, const float f) { a->x /= f; a->y /= f; a->z /= f; }
void vec4_mdiv(vec4 *a, const float f) { a->x /= f; a->y /= f; a->z /= f; a->w /= f; }
void vec2_mnor(vec2 *a) { vec2_mdiv(a, vec2_len(*a)); }
void vec3_mnor(vec3 *a) { vec3_mdiv(a, vec3_len(*a)); }
void vec4_mnor(vec4 *a) { vec4_mdiv(a, vec4_len(*a)); }

void vec3_mprj(vec3 *x, const mat4 m) {
  *x = CLIT(vec3){
    .x = m[0] * x->x + m[1] * x->y + m[ 2] * x->z + m[ 3] + m[12],
    .y = m[4] * x->x + m[5] * x->y + m[ 6] * x->z + m[ 7] + m[13],
    .z = m[8] * x->x + m[9] * x->y + m[10] * x->z + m[11] + m[14],
  };
}
vec3 vec3_tripointFace(const vec3 p0, const vec3 p1, const vec3 p2) {
/*
 * A = x1,y1,z1 - x0,y0,z0
 * B = x2,y2,z2 - x0,y0,z0
 * C = (y1-y0)(z2-z0) - (z1-z0)(y2-y0)
 *     (z1-z0)(x2-x0) - (x1-x0)(z2-z0)
 *     (x1-x0)(y2-y0) - (y1-y0)(x2-x0)
 * C = (y0z1+y1z2+y2z0)-(y0z2+y1z0+y2z1)
 *     (x2z1+x1z0+x0z2)-(z1x0+z0x2+z2x1)
 *     (x1y2+y1x0+y0x2)-(x1y0+x0y2+y1x2)
 * C = y0(z1-z2) + y1(z2-z0) + y2(z0-z1)
 *     z0(x1-x2) + z1(x2-z0) + z2(x0-x1)
 *     x0(y1-y2) + x1(y2-y0) + x2(y0-y1)
 * LenC =
 *     y0(z1-z2)(y0(z1-z2) + 2*y1(z1-z2))
 *     y1(z2-z0)(y1(z2-z0) + 2*y2(z0-z1))
 *     y2(z0-z1)(y2(z0-z1) + 2*y0(z1-z2))
 *     z0z0(x1-x2)(x1-x2) + 2*z0z1(x1-x2)(x2-x0)
 *     z1z1(x2-x0)(x2-x0) + 2*z0z2(x1-x2)(x0-x1)
 *     z2z2(x0-x1)(x0-x1) + 2*z1z2(x2-x0)(x0-x1)
 *     x0x0(y1-y2)(y1-y2) + 2*x0x1(y1-y2)(y2-y0)
 *     x1x1(y2-y0)(y2-y0) + 2*x0x2(y1-y2)(y0-y1)
 *     x2x2(y0-y1)(y0-y1) + 2*x1x2(y2-y0)(y0-y1)
 *     
 *     
 *  
 */
  vec3 r = CLIT(vec3) {
    p0.y*(p1.z-p2.z) + p1.y*(p2.z-p0.z) + p2.y*(p0.z-p1.z),
    p0.z*(p1.x-p2.x) + p1.z*(p2.x-p0.x) + p2.z*(p0.x-p1.x),
    p0.x*(p1.y-p2.y) + p1.x*(p2.y-p0.y) + p2.x*(p0.y-p1.y),
  };
  vec3_mdiv(&r, vec3_len(r));
  return r;
}
// operator modify, 0 success 1 fail
void mat4_midt(mat4 r) {
  mat4__foreach2D(i,j)
    r[i * MAT4S + j] = (i == j) * 1.0f;
}
void mat4_mtrnp(mat4 r) {
  float t;
  mat4__foreach2D(i,j) if (j > i) {
    t = r[i * MAT4S + j];
    r[i * MAT4S + j] = r[j * MAT4S + i];
    r[j * MAT4S + i] = t;
  }
}
void mat4_mmulf(mat4 r, const float s) {
  mat4__foreach(i) r[i] *= s;
}
void mat4_mdivf(mat4 r, const float s) {
  mat4__foreach(i) r[i] /= s;
}
void mat4_madd(mat4 a,const mat4 b) {
  mat4__foreach(i) a[i] += b[i];
}
void mat4_msub(mat4 a,const mat4 b) {
  mat4__foreach(i) a[i] -= b[i];
}
void mat4_mmul(mat4 a,const mat4 b) {
  mat4 t = {0};
  mat4__foreach2D(i,j) mat4__foreachSide(k)
    t[i * MAT4S + k] += a[i * MAT4S + j] * b[j * MAT4S + k];
  memcpy(a, t, MAT4ZB);
}
void mat4_mtrns(mat4 a, const vec3 m) {
  a[3 * MAT4S + 0] += m.x;
  a[3 * MAT4S + 1] += m.y;
  a[3 * MAT4S + 2] += m.z;
}
