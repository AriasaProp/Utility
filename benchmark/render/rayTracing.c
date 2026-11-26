#include "stb/local.h"
#include "stb/image_write.h"
#include "math/mathobj.h"
#include "math/color.h"
#include "util/console_out.h"
#include "array/darray.h"
#include "common.h"
#include <sys/stat.h>
#include <errno.h>

#define TEMP_STRING_LEN 257
#define BIN_DIR    "bin"
#define RENDER_DIR BIN_DIR"/render"
#if QUALITY == 1
  #define QUALITY_NAME   "QVGA"
  #define QUALITY_WIDTH  320
  #define QUALITY_HEIGHT 240
#elif QUALITY == 2
  #define QUALITY_NAME   "HVGA"
  #define QUALITY_WIDTH  480
  #define QUALITY_HEIGHT 320
#elif QUALITY == 3
  #define QUALITY_NAME   "WVGA"
  #define QUALITY_WIDTH  800
  #define QUALITY_HEIGHT 480
#elif QUALITY == 4
  #define QUALITY_NAME   "FWVGA"
  #define QUALITY_WIDTH  854
  #define QUALITY_HEIGHT 480
#elif QUALITY == 5
  #define QUALITY_NAME   "HD"
  #define QUALITY_WIDTH  1280
  #define QUALITY_HEIGHT 720
#elif QUALITY == 6
  #define QUALITY_NAME   "WXGA"
  #define QUALITY_WIDTH  1280
  #define QUALITY_HEIGHT 800
#elif QUALITY == 7
  #define QUALITY_NAME   "FHD"
  #define QUALITY_WIDTH  1920
  #define QUALITY_HEIGHT 1080
#elif QUALITY == 8
  #define QUALITY_NAME   "QHD2K"
  #define QUALITY_WIDTH  2048
  #define QUALITY_HEIGHT 1080
#elif QUALITY == 9
  #define QUALITY_NAME   "WQHD"
  #define QUALITY_WIDTH  2560
  #define QUALITY_HEIGHT 1440
#elif QUALITY == 10
  #define QUALITY_NAME   "UHD4K"
  #define QUALITY_WIDTH  3840
  #define QUALITY_HEIGHT 2160
#elif QUALITY == 11
  #define QUALITY_NAME   "UHD5K"
  #define QUALITY_WIDTH  5120
  #define QUALITY_HEIGHT 2880
#elif QUALITY == 12
  #define QUALITY_NAME   "UHD8K"
  #define QUALITY_WIDTH  7680
  #define QUALITY_HEIGHT 4320
#else
  #define QUALITY 0
  #define QUALITY_NAME   "QQVGA"
  #define QUALITY_WIDTH  160
  #define QUALITY_HEIGHT 120
#endif
// Field of view => 27° => 0.15 * M_PI
#define FOV_RAD      .15f * M_PI
#define PLANE_NEAR   15
#define PLANE_FAR    27000
#define RAY_EPSILON  1e-6

static float hitSphere(const vec3, float, const vec3, const vec3);

int main (int UNUSED_ARG(argc), char **UNUSED_ARG(argv)) {
	PRINT_INF("rayTracing quality %d\n", QUALITY);
	int res = EXIT_FAILURE, r;
	iter i; // temporary iterator
	//char temp[TEMP_STRING_LEN+1]; 
	rgbu pixels[QUALITY_WIDTH * QUALITY_HEIGHT] = {0};
	image_bitmap ib = {
    .w = QUALITY_WIDTH,
    .h = QUALITY_HEIGHT,
    .bpc = 1,
    .chnl = 3,
  	.data = CAST(ubyte*)pixels,
  };
  // create bin
  r =
#ifdef _WIN32
    _mkdir(BIN_DIR);
#else
    mkdir(BIN_DIR, 0755);
#endif
  if (r < 0) {
    switch (errno) {
    case EEXIST: break;
    default:
      PRINT_ERR("could not create directory %s\n", strerror(errno));
      goto end;
    }
  }
  r =
#ifdef _WIN32
  	_mkdir(RENDER_DIR);
#else
		mkdir(RENDER_DIR, 0755);
#endif
  if (r < 0) {
    switch (errno) {
    case EEXIST: break;
    default:
      PRINT_ERR("could not create directory %s\n", strerror(errno));
      goto end;
    }
  }
  const struct {
    float invFocalLength, invAspectRatio, clipNear, clipFar, invViewDepth;
    uvec2 res;
    mat4 trans; // camera transform
  } camera = {
    .invFocalLength = imath_cot(FOV_RAD * .5f),
    .invAspectRatio = CAST(float)QUALITY_HEIGHT / CAST(float)QUALITY_WIDTH,
    .clipNear = PLANE_NEAR,
    .clipFar = PLANE_FAR,
    .invViewDepth = -1.f / (camera.clipFar - camera.clipNear),
    // set camera perspective
    .trans = {
      camera.invFocalLength,
      0.f, 0.f, 0.f, 0.f,
      camera.invFocalLength * camera.invAspectRatio,
      0.f, 0.f, 0.f, 0.f,
      (camera.clipFar + camera.clipNear) * camera.invViewDepth,
      2.f * camera.clipFar * camera.clipNear * camera.invViewDepth,
      0.f, 0.f,
      1.f,
      0.f,
    },
    .res = CLIT(uvec2){ QUALITY_WIDTH, QUALITY_HEIGHT },
  };
  // array of rays
  typedef struct {
    uvec2 idx; // index color contribution in screen
    vec3 org, dir;
    vec4 clr; // color result
    float tribute; // result contribution to screen
  } Ray;
  Ray tempRay = {
    .idx = {0}, .org = {0}, .dir = {0}, .clr = {0},
    .tribute = 1.f,
  };
  typedef struct {
    vec3 p[3];
    rgbf clr;
  } Triangle;
  Triangle tempTriangle = {0};
  struct {
    Triangle *items;
    iter cap, count;
  } triangles = {0};
  struct {
    Ray *items;
    iter cap, count;
  } rays = {0};
  // add original rays
  {
    vec3 camPos = mat4_pos(camera.trans);
    vec3 botLeftPlane = CLIT(vec3){-.5f, -.5f, 0};
    for (tempRay.idx.y = 0, i = 0; tempRay.idx.y < camera.res.y; ++tempRay.idx.y) {
      for (tempRay.idx.x = 0; tempRay.idx.x < camera.res.x; ++tempRay.idx.x, ++i) {
        // position on 2D plane
        tempRay.org = vec3_add(botLeftPlane, CLIT(vec3){CAST(float)tempRay.idx.x / (camera.res.x - 1), CAST(float)tempRay.idx.y / (camera.res.y - 1), 0.f});
        tempRay.dir = vec3_nor(vec3_sub(tempRay.org, camPos));
        darray_append(&rays, tempRay);
        // printf("org: "VEC3_LIT", dir: "VEC3_LIT"\n",VEC3_ARG(tempRay.org), VEC3_ARG(tempRay.dir));
        // pixels[i] = color_rgbftou(CLIT(rgbf){fabs(tempRay.dir.x), fabs(tempRay.dir.y), 0.f * tempRay.dir.z});
      }
    }
  }
  // add triangles
  {
    // square
    float side = 1.f / camera.invFocalLength;
    vec3 rPos = {
      0,0,
      ((1.5f + 0) * (camera.clipNear - camera.clipFar) - 2.f * camera.clipFar * camera.clipNear) / (camera.clipFar + camera.clipNear)
    };
    PRINT_INF("p: "VEC3_LIT", f: %f\n", VEC3_ARG(rPos), side);
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, -.5f, 0}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, -.5f, 0}, side));
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f,  .5f, 0}, side));
    tempTriangle.clr  = CLIT(rgbf){1.f,0.f,0.f};
    vec3_mprj(tempTriangle.p + 0, camera.trans);
    vec3_mprj(tempTriangle.p + 1, camera.trans);
    vec3_mprj(tempTriangle.p + 2, camera.trans);
    PRINT_INF("∆: "VEC3_LIT" "VEC3_LIT" "VEC3_LIT"\n", VEC3_ARG(tempTriangle.p[0]), VEC3_ARG(tempTriangle.p[1]), VEC3_ARG(tempTriangle.p[2]));
    darray_append(&triangles, tempTriangle);
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, .5f, 0}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f,-.5f, 0}, side));
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, .5f, 0}, side));
    tempTriangle.clr  = CLIT(rgbf){0.f,1.f,0.f};
    vec3_mprj(tempTriangle.p + 0, camera.trans);
    vec3_mprj(tempTriangle.p + 1, camera.trans);
    vec3_mprj(tempTriangle.p + 2, camera.trans);
    PRINT_INF("∆: "VEC3_LIT" "VEC3_LIT" "VEC3_LIT"\n", VEC3_ARG(tempTriangle.p[0]), VEC3_ARG(tempTriangle.p[1]), VEC3_ARG(tempTriangle.p[2]));
    darray_append(&triangles, tempTriangle);
  }
  // loop each ray
  // temporary variable
  vec3 vA, vB, vN, vP, vT;
  float dist;
  rgbu *tC;
  const vec3 cp = vec3_prj(CLIT(vec3){0,0,
    (1.5f + 2.f * camera.clipFar * camera.clipNear / (camera.clipFar - camera.clipNear)) /
    (-(camera.clipFar + camera.clipNear) / (camera.clipFar - camera.clipNear))
                                     }, camera.trans);
  while (rays.count) {
    tempRay = darray_pop(&rays);
    tC = pixels + (tempRay.idx.y * camera.res.x + tempRay.idx.x);
    // background color
    ubyte d = 69 * CAST(float)(tempRay.idx.y / (camera.res.y - 1.f));
    *tC = CLIT(rgbu){0xff - (d * 2), 0xff - d, 0xff};
    // hit distance sphere ?
    if (0) {
      dist = hitSphere(cp, .15f, tempRay.org, tempRay.dir);
      if (dist > 0.f) {
        vec3 N = vec3_sub(vec3_add(tempRay.org, vec3_scl(tempRay.dir, dist)), CLIT(vec3){0,0,.5f});
        vec3_mnor(&N);
        *tC = CLIT(rgbu){(N.x + 1.f) * 127, (N.y + 1.f) * 127, (N.z + 1.f) * 127};
        continue;
      }
    }
    // hit distance triangle ?
    // int hitI = 0;
    for (i = 0; i < triangles.count; ++i) {
      // get triangle
      tempTriangle = triangles.items[i];
      // get normals
      vA = vec3_sub(tempTriangle.p[1], tempTriangle.p[0]);
      vB = vec3_sub(tempTriangle.p[2], tempTriangle.p[0]);
      vN = vec3_crs(vA, vB);
      // is ray dir & triangle normal are facing each other not 0
      dist = vec3_dot(vN, tempRay.dir);
      if (dist < RAY_EPSILON) continue;
      // is ray hit the plane where triangle lies on
      dist = (vec3_dot(vN, tempTriangle.p[0]) - vec3_dot(vN, tempRay.org)) / dist;
      if (dist < 0.f) continue;
      // ray hit plane pos
      vT = vec3_scl(tempRay.dir, dist);
      vP = vec3_add(tempRay.org, vT);
      // is ray hit triangle
      vT = vec3_sub(vP, tempTriangle.p[0]);
      vT = vec3_crs(vA, vT);
      if (vec3_dot(vN, vT) < 0.f) continue;
      // hitI = hitI < 1 ? 1 : hitI;
      vT = vec3_crs(vec3_sub(tempTriangle.p[2], tempTriangle.p[1]), vec3_sub(vP, tempTriangle.p[1]));
      if (vec3_dot(vN, vT) < 0.f) continue;
      // hitI = hitI < 2 ? 2 : hitI;
      vT = vec3_sub(vP, tempTriangle.p[2]);
      vT = vec3_crs(vec3_neg(vB), vT);
      if (vec3_dot(vN, vT) < 0.f) continue;
      // hitI = hitI < 3 ? 3 : hitI;
      *tC = color_rgbftou(tempTriangle.clr);
      break;
    }
    // if (hitI) PRINT_INF("ID: "UVEC2_LIT" -> %d\n", UVEC2_ARG((tempRay.idx)), hitI);
  }
  if (!image_write(RENDER_DIR"/"QUALITY_NAME"_raytracing.png", ib, ImageFile_PNG)) {
    PRINT_ERR("could not create image file %s\n", strerror(errno));
    goto end;
  }
	res = EXIT_SUCCESS;
end:
  darray_free(&rays);
	return res;
}


float hitSphere(const vec3 p, float r, const vec3 o, const vec3 d) {
  vec3 oc = vec3_sub(p, o);
  float a = vec3_dot(d,d);
  float b = -2.0 * vec3_dot(d, oc);
  float c = vec3_dot(oc, oc) - r*r;
  float disc = b*b - 4*a*c;
  if (disc > 0) disc = (b + imath_sqrt(disc)) / (-2.f * a);
  return disc;
}
