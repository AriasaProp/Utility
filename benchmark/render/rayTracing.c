#include "stb/local.h"
#include "stb/image_write.h"
#include "math/mathobj.h"
#include "math/color.h"
#include "util/console_out.h"
#include "array/darray.h"
#include "common.h"
#include <sys/stat.h>
#include <errno.h>

// #define CIRCLE_TEST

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
#define HFOV_RAD      (.15f * M_PI * .5f)
#define PLANE_NEAR    10
#define SPACE_VIEW   100
#define RAY_EPSILON  1e-6

static int create_directory(const char *);

int main (int UNUSED_ARG(argc), char **UNUSED_ARG(argv)) {
	PRINT_INF("rayTracing quality %d\n", QUALITY);
	int res = EXIT_FAILURE;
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
  if (create_directory(BIN_DIR) || create_directory(RENDER_DIR)) goto end;
  // constants
  const struct {
    vec3 pos;
    mat4 trans;
    float aspect_ratio;
  } camera = {
    .aspect_ratio =   CAST(float)QUALITY_WIDTH / CAST(float)QUALITY_HEIGHT,
    .pos = {0},
    .trans = {
      imath_cot(HFOV_RAD), 0, 0, 0,
      0, imath_cot(HFOV_RAD), 0, 0,
      0, 0, (1.f + (PLANE_NEAR / CAST(float)SPACE_VIEW)), 1.f,
      0, 0,-(1.f + (PLANE_NEAR / CAST(float)SPACE_VIEW)) * PLANE_NEAR, 0.f,
    },
  };
  // array of rays
  typedef struct {
    uvec2 idx; // index color contribution in screen
    vec3 org, dir; // vector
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
  // graphics plane location
  // add original rays
  darray_reserve(&rays, QUALITY_WIDTH * QUALITY_HEIGHT);
  {
    Ray *cray;
    for (uvec2 id = {0}; id.y < QUALITY_HEIGHT; ++id.y) {
      for (id.x = 0; id.x < QUALITY_WIDTH; ++id.x) {
        cray = rays.items + (rays.count++);
        cray->idx = id;
        // position on 2D plane
        cray->org = vec3_add(camera.pos, CLIT(vec3){
          (CAST(float)id.x - QUALITY_WIDTH  * .5f) / QUALITY_WIDTH  * SPACE_VIEW * camera.aspect_ratio,
          (CAST(float)id.y - QUALITY_HEIGHT * .5f) / QUALITY_HEIGHT * SPACE_VIEW,
          0.f,
        });
        cray->dir = CLIT(vec3){0.f, 0.f, 1.f};
      }
    }
  }
  // add triangles
  {
    // add square
    vec3 rPos = { 0.f, 0.f, 28.f};
    float side = 26.f;
    // front red
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f,  .5f, -.5f}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, -.5f, -.5f}, side));
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, -.5f, -.5f}, side));
    tempTriangle.clr  = CLIT(rgbf){1.f, 0.f, 0.f};
    darray_append(&triangles, tempTriangle);
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f,  .5f, -.5f}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, -.5f, -.5f}, side));
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f,  .5f, -.5f}, side));
    tempTriangle.clr  = CLIT(rgbf){1.f, 0.f, 0.f};
    darray_append(&triangles, tempTriangle);
    // front blue
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, -.5f, -.5f}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, -.5f,  .5f}, side));
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, -.5f,  .5f}, side));
    tempTriangle.clr  = CLIT(rgbf){0.f, 0.f, 1.f};
    darray_append(&triangles, tempTriangle);
    // 
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, -.5f, -.5f}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, -.5f,  .5f}, side));
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, -.5f, -.5f}, side));
    tempTriangle.clr  = CLIT(rgbf){0.f, 0.f, 1.f};
    darray_append(&triangles, tempTriangle);
    // back green
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f,  .5f,  .5f}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f, -.5f,  .5f}, side));
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, -.5f,  .5f}, side));
    tempTriangle.clr  = CLIT(rgbf){0.f, 1.f, 0.f};
    darray_append(&triangles, tempTriangle);
    tempTriangle.p[0] = vec3_add(rPos, vec3_scl(CLIT(vec3){ .5f,  .5f,  .5f}, side));
    tempTriangle.p[1] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f, -.5f,  .5f}, side));
    tempTriangle.p[2] = vec3_add(rPos, vec3_scl(CLIT(vec3){-.5f,  .5f,  .5f}, side));
    tempTriangle.clr  = CLIT(rgbf){0.f, 1.f, 0.f};
    darray_append(&triangles, tempTriangle);
  }
  // loop each ray
  // temporary variable
  float dist;
  rgbu *tC;
#ifdef CIRCLE_TEST
  const struct {
    vec3 pos;
    float radius;
  } sphere = {
    .pos = {0,0,0},
    .radius = 25.f,
  };
#else
  vec3 vA, vB, vN, vP, vT;
#endif
  while (rays.count) {
    tempRay = darray_pop(&rays);
    tC = pixels + (tempRay.idx.y * QUALITY_WIDTH + tempRay.idx.x);
    // background black color
    *tC = CLIT(rgbu){0};
#ifdef CIRCLE_TEST
    // hit distance sphere ?
    {
      vec3 oc = vec3_sub(vec3_prj(sphere.pos,camera.trans), tempRay.org);
      float a = vec3_dot(tempRay.dir, tempRay.dir);
      float b = vec3_dot(tempRay.dir, oc);
      float c = vec3_dot(oc, oc) - sphere.radius * sphere.radius;
      dist = b * b - a * c;
      if (dist > 0.f) dist = (b - imath_sqrt(dist / 8.f)) / a;
      if (dist > 0.f) {
        vec3 N = vec3_sub(vec3_add(tempRay.org, vec3_scl(tempRay.dir, dist)), CLIT(vec3){0.f,0.f,.5f});
        vec3_mnor(&N);
        *tC = CLIT(rgbu){(N.x + 1.f) * 127, (N.y + 1.f) * 127, (N.z + 1.f) * 127};
      }
    }
#else
    // hit distance triangle ?
    // int hitI = 0;
    for (i = 0; i < triangles.count; ++i) {
      // get triangle
      tempTriangle = triangles.items[i];
      vec3_mprj(tempTriangle.p + 0, camera.trans);
      vec3_mprj(tempTriangle.p + 1, camera.trans);
      vec3_mprj(tempTriangle.p + 2, camera.trans);
      // PRINT_INF("∆: "VEC3_LIT" "VEC3_LIT" "VEC3_LIT"\n", VEC3_ARG(tempTriangle.p[0]), VEC3_ARG(tempTriangle.p[1]), VEC3_ARG(tempTriangle.p[2]));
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
#endif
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

static int create_directory(const char *path) {
#ifdef _WIN32
#   define MKDIR(X) _mkdir(X)
#else
#   define MKDIR(X) mkdir(X, 0755)
#endif
  int r = MKDIR(path);
  if (r < 0) {
    switch (errno) {
    case EEXIST: break;
    default:
      PRINT_ERR("could not create \"%s\" directory %s\n", path, strerror(errno));
      return -1;
    }
  }
  return 0;
}