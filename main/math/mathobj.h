/* *****************************************************************************
 * mathobj.h v0.0.0000
 * 
 * Mathematics Object
 * 
 * 
 * 
 * *****************************************************************************/

#ifndef _MATHOBJ_INCLUDED_
#define _MATHOBJ_INCLUDED_

typedef struct { uint x, y; } uvec2;
typedef struct { uint x, y, z; } uvec3;
typedef struct { uint x, y, z, w; } uvec4;

typedef struct { int x, y; } ivec2;
typedef struct { int x, y, z; } ivec3;
typedef struct { int x, y, z, w; } ivec4;

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z; } vec3;
typedef struct { float x, y, z, w; } vec4;

#define UVEC2_LIT    "(%d,%d)"
#define IVEC2_LIT    "(%d,%d)"
#define VEC2_LIT     "(%05.2f,%05.2f)"
#define VEC3_LIT     "(%05.2f,%05.2f,%05.2f)"
#define VEC4_LIT     "(%05.2f,%05.2f,%05.2f,%05.2f)"
#define MAT4_LIT     "  [%05.2f,%05.2f,%05.2f,%05.2f]\n" \
                     "  [%05.2f,%05.2f,%05.2f,%05.2f]\n" \
                     "  [%05.2f,%05.2f,%05.2f,%05.2f]\n" \
                     "  [%05.2f,%05.2f,%05.2f,%05.2f]\n"
#define UVEC2_ARG(V) (V).x, (V).y
#define IVEC2_ARG(V) (V).x, (V).y
#define VEC2_ARG(V)  (V).x, (V).y
#define VEC3_ARG(V)  (V).x, (V).y, (V).z
#define VEC4_ARG(V)  (V).x, (V).y, (V).z, (V).w
#define MAT4_ARG(M)  (M)[0], (M)[1], (M)[2], (M)[3], \
                     (M)[4], (M)[5], (M)[6], (M)[7], \
                     (M)[8], (M)[9], (M)[10], (M)[11], \
                     (M)[12], (M)[13], (M)[14], (M)[15],

typedef float mat4[16];

#define MAT4_IDT CLIT(mat4){1.f,0.f,0.f,0.f, 0.f,1.f,0.f,0.f, 0.f,0.f,1.f,0.f, 0.f,0.f,0.f,1.f }

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

vec3 vec3_fromVec2(const vec2, const float);
vec4 vec4_fromVec3(const vec3, const float);
vec4 vec4_fromVec2(const vec2, const vec2);

vec2 vec2_add(const vec2, const vec2);
vec3 vec3_add(const vec3, const vec3);
vec4 vec4_add(const vec4, const vec4);
vec2 vec2_sub(const vec2, const vec2);
vec3 vec3_sub(const vec3, const vec3);
vec4 vec4_sub(const vec4, const vec4);
vec2 vec2_dif(const vec2, const vec2);
vec3 vec3_dif(const vec3, const vec3);
vec4 vec4_dif(const vec4, const vec4);
vec2 vec2_scl(const vec2, const float);
vec3 vec3_scl(const vec3, const float);
vec4 vec4_scl(const vec4, const float);
vec2 vec2_div(const vec2, const float);
vec3 vec3_div(const vec3, const float);
vec4 vec4_div(const vec4, const float);
vec2 vec2_nor(const vec2);
vec3 vec3_nor(const vec3);
vec4 vec4_nor(const vec4);
vec2 vec2_crs(const vec2);
vec3 vec3_crs(const vec3, const vec3);
vec4 vec4_crs(const vec4, const vec4, const vec4);
vec3 vec3_prj(const vec3, const mat4);
vec2 vec2_neg(const vec2);
vec3 vec3_neg(const vec3);
vec4 vec4_neg(const vec4);
// property
float vec2_len(const vec2);
float vec3_len(const vec3);
float vec4_len(const vec4);
float vec2_dis(const vec2, const vec2);
float vec3_dis(const vec3, const vec3);
float vec4_dis(const vec4, const vec4);
float vec2_dot(const vec2, const vec2);
float vec3_dot(const vec3, const vec3);
float vec4_dot(const vec4, const vec4);
float vec2_rad(const vec2, const vec2);
vec3   mat4_pos  (const mat4);
bool   mat4_is0  (const mat4);  // operaror compare
bool   mat4_equal(const mat4, const mat4);  // operaror compare
float  mat4_det  (const mat4);
// modify
void vec2_madd(vec2*, const vec2);
void vec3_madd(vec3*, const vec3);
void vec4_madd(vec4*, const vec4);
void vec2_msub(vec2*, const vec2);
void vec3_msub(vec3*, const vec3);
void vec4_msub(vec4*, const vec4);
void vec2_mdif(vec2*, const vec2);
void vec3_mdif(vec3*, const vec3);
void vec4_mdif(vec4*, const vec4);
void vec2_mmul(vec2*, const float);
void vec3_mmul(vec3*, const float);
void vec4_mmul(vec4*, const float);
void vec2_mdiv(vec2*, const float);
void vec3_mdiv(vec3*, const float);
void vec4_mdiv(vec4*, const float);
void vec2_mnor(vec2*);
void vec3_mnor(vec3*);
void vec4_mnor(vec4*);
void vec3_mprj(vec3*, const mat4);
void mat4_midt (mat4);
void mat4_mtrnp(mat4);
void mat4_mmulf(mat4,const float);
void mat4_mdivf(mat4,const float);
void mat4_madd (mat4,const mat4);
void mat4_msub (mat4,const mat4);
void mat4_mmul (mat4,const mat4);

// operator transform modify
void mat4_mtrns(mat4, const vec3);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif //_MATHOBJ_INCLUDED_
