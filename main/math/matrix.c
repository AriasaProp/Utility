/* *****************************************************************************
 * 
 * matrix.c v0.0.0000
 * 
 * Marrix(x,y) object
 *
 *  Matrix Initialize
 *      cols ->
 *  rows 00  01   02   03  ....
 *   |   10  11   12   13  .....
 *   v   20  21   22   23  .....
 *       .0  .1   .2   .3  ....
 *
 * index follows by [rows, cols]
 *
 * 
 * 
 * 
 *       
 * *****************************************************************************/



#include "math/matrix.h"
#include "common.h"

#define EPSILON            1.0e-24f
#define FZ                 (sizeof(float))
#define float__0(x)        (imath_fabs(x) < EPSILON)
#define float__eq(x,y)     float__0((x) - (y))
#define mat__empty(M)      !((M)->cols && (M)->rows)
#define mat__size(M)       ((M)->cols * (M)->rows)
#define mat__bytes(M)      (mat__size((M)) * FZ)
#define mat__idx(M, x, y)  (M)->data[(y)*(M)->cols+(x)]
#define mat__foreachRow(M,i)   for (iter i = 0; i < (M)->rows; ++i)
#define mat__foreachCol(M,i)   for (iter i = 0; i < (M)->cols; ++i)
#define mat__foreach(M,i)      for (iter i = 0; i < mat__size((M)); ++i)
#define mat__foreach2D(M,i,j)  for (iter i = 0, j; i < (M)->rows; ++i) for(j = 0; j < (M)->cols; ++j)

static inline int    matrix__dim_eq (const matrix a, const matrix b) {
  return (a.rows == b.rows) && (a.cols == b.cols);
}
static inline int    matrix__squared(const matrix a) {
  return a.cols == a.rows;
} 
static int           matrix__data_eq(const float *a, const float *b, iter s) {
  for (iter i = 0; i < s; ++i) if (!float__eq(a[i], b[i])) return 0;
  return 1;
}
static inline float *matrix__datadup(const matrix r) {
  iter bytes = mat__bytes(&r);
  float *ret = CAST(float*)malloc(bytes);
  memcpy(ret, r.data, bytes);
  return ret;
}

// initialize
matrix matrix_idt(iter cols,iter rows) {
  matrix r = {cols, rows, CAST(float*)calloc(FZ, cols*rows)};
  for(iter i = 0, j = MIN(cols,rows); i < j; ++i) mat__idx(&r,i,i) = 1.0;
  return r;
}
inline matrix matrix_dup(const matrix a) {
  return (matrix){a.cols, a.rows, matrix__datadup(a)};
}
inline void matrix_move(matrix *a, matrix *b) {
  a->data = CAST(float*)realloc(a->data, mat__bytes(b));
  memcpy(a->data, b->data, FZ * mat__size(b));
  a->cols = b->cols;
  a->rows = b->rows;
  matrix_free(b);
}
void matrix_midt(matrix *r) {
  memset(r->data, 0, mat__bytes(r));
  for(iter i = 0, j = MIN(r->cols,r->rows); i < j; ++i) mat__idx(r,i,i) = 1.0;
}
inline void matrix_set(matrix *a, const matrix b) {
  a->cols = b.cols;
  a->rows = b.rows;
  a->data = CAST(float*)realloc(a->data, mat__bytes(&b));
}
// free
void matrix_free(matrix *r) {
  free(r->data);
  memset(r, 0, sizeof(matrix));
}
inline iter matrix_size (const matrix a) {
  return a.cols * a.rows;
}
inline iter matrix_bytes(const matrix a) {
  return matrix_size(a) * FZ;
}
// operaror compare
int matrix_equal(const matrix a, const matrix b) {
  return matrix__dim_eq(a,b) && matrix__data_eq(a.data, b.data, mat__size(&a));
}
// property
float matrix_det(const matrix r) {
  float res = 0.0f;
  if (matrix__squared(r)) {
    if (r.cols == 1) return r.data[0];
    float pm,mm;
    for (iter i = 1; i < r.rows; ++i) {
      mm = pm = 1.0f;
      mat__foreachCol(&r, j) {
        pm *= mat__idx(&r, (i - 1 + j) % r.cols, j);
        mm *= mat__idx(&r, (r.cols - i + j) % r.cols, j);
      }
      res += pm - mm;
    }
  }
  return res;
}
matrix matrix_minor(const matrix a, iter i, iter j) {
  matrix r = {.cols = a.cols - 1, .rows = a.rows - 1};
  if (!mat__empty(&r)) {
    r.data = CAST(float*)malloc(mat__bytes(&r));
    mat__foreach2D(&a, x, y) {
      if (x == i || y == j) continue;
      mat__idx(&r, x - (x > i), y - (y > j)) = mat__idx(&a, x, y);
    }
  }
  return r;
}
matrix matrix_trn (const matrix r) {
  matrix d = {r.cols, r.rows, CAST(float*)malloc(mat__bytes(&r))};
  mat__foreach2D(&d,i,j) mat__idx(&d, j, i) = mat__idx(&r, i, j);
  return d;
}
matrix matrix_cof (const matrix r) {
  matrix d = {r.cols, r.rows, CAST(float*)malloc(mat__bytes(&r))};
  mat__foreach2D(&d,i,j) {
    matrix m = matrix_minor(r,i,j);
    mat__idx(&d,i,j) = matrix_det(m) * (1 - 2*((j&1)^(i&1)));
    matrix_free(&m);
  }
  return d;
}

matrix matrix_adj (const matrix r) {
  matrix d = {0};
  // is non square matrix can do adjoint?
  if (matrix__squared(r)) {
    d = (matrix){r.cols, r.rows, CAST(float*)malloc(mat__bytes(&r))};
    mat__foreach2D(&d,i,j) {
      matrix m = matrix_minor(r,i,j);
      mat__idx(&d,j,i) = matrix_det(m);
      mat__idx(&d,j,i)*= (1.0f - 2.0f*((j&1)^(i&1)));
      matrix_free(&m);
    }
  }
  return d;
}
matrix matrix_inv (const matrix r) {
  matrix d = {0};
  float det = matrix_det(r);
  if (!float__0(det)) {
    d = matrix_adj(r);
    if (mat__empty(&d))
      matrix_free(&d);
    else
      matrix_mdivf(&d, det);
  }
  return d;
}
matrix matrix_mulf(const matrix a, float s) {
  matrix r = {a.cols, a.rows, CAST(float*)malloc(mat__bytes(&a))};
  mat__foreach(&r,i) r.data[i] = a.data[i] * s;
  return r;
}
matrix matrix_divf(const matrix a, float s) {
  matrix r = {a.cols, a.rows, CAST(float*)malloc(mat__bytes(&a))};
  mat__foreach(&r,i) r.data[i] = a.data[i] / s;
  return r;
}
matrix matrix_add (const matrix a, const matrix b) {
  matrix r = {a.cols, a.rows, CAST(float*)malloc(mat__bytes(&a))};
  mat__foreach(&r,i) r.data[i] = a.data[i] + b.data[i];
  return r;
}
matrix matrix_sub (const matrix a, const matrix b) {
  matrix r = {a.cols, a.rows, CAST(float*)malloc(mat__bytes(&a))};
  mat__foreach(&r,i) r.data[i] = a.data[i] - b.data[i];
  return r;
}
matrix matrix_mul (const matrix a,const matrix b) {
  matrix d = {
    .cols = a.cols,
    .rows = b.rows,
    .data = NULL,
  };
  if (mat__size(&d) && (a.cols == b.rows)) {
    d.data = CAST(float*) calloc(FZ, mat__size(&d));
    mat__foreach2D(&a,i,j) mat__foreachCol(&b, k)
      mat__idx(&d, k, i) = imath_fma(mat__idx(&a, j, i), mat__idx(&b, k, j), mat__idx(&d, k, i));
  }
  return d;
}
inline matrix matrix_div (const matrix a,const matrix b) {
  matrix d = matrix_dup(a);
  if (matrix_mdiv(&d, b)) matrix_free(&d);
  return d;
}
// TODO: may bug on non square
void       matrix_mtrn(matrix *r) {
  if (!mat__size(r)) return;
  if (r->cols == r->rows) { // squared
    for(iter i = 0, j; i < r->rows; ++i) for (j = i; (++j) < r->cols; )
      util_memswap(r->data + (r->cols * i + j), r->data + (r->cols * j + i), FZ);
  } else { // non squared
    float *dup = CAST(float*)malloc(mat__bytes(r));
    mat__foreach2D(r, i, j) dup[r->cols * j + i] = mat__idx(r, i, j);
    r->cols ^= r->rows;
    r->rows ^= r->cols;
    r->cols ^= r->rows;
    memcpy(r->data, dup, mat__bytes(r));
    free(dup);
  }
}
inline void matrix_mcof(matrix *r) {
  matrix d = matrix_cof(*r);
  matrix_move(r, &d);
}
// operator modify, 0 success 1 fail
inline int matrix_madj(matrix *r) {
  matrix d = matrix_adj(*r);
  if (mat__empty(&d)) return 1;
  matrix_move(r, &d);
  return 0;
}
inline int matrix_minv (matrix *r) {
  float det = matrix_det(*r);
  if (float__0(det) || matrix_madj(r)) return 1;
  matrix_mdivf(r, det);
  return 0;
}
void       matrix_mmulf(matrix *r, float s) {
  mat__foreach(r,i) r->data[i] *= s;
}
void       matrix_mdivf(matrix *r, float s) {
  mat__foreach(r,i) r->data[i] /= s;
}
int        matrix_madd(matrix *a,const matrix b) {
  if (!matrix__dim_eq(*a,b)) return 1; 
  mat__foreach(a,i) a->data[i] += b.data[i];
  return 0;
}
int        matrix_msub(matrix *a,const matrix b) {
  if (!matrix__dim_eq(*a,b)) return 1; 
  mat__foreach(a,i) a->data[i] -= b.data[i];
  return 0;
}
inline int matrix_mmul(matrix *a,const matrix b) {
  matrix d = matrix_mul(*a, b);
  if (mat__empty(&d)) return 1;
  matrix_move(a, &d);
  return 0;
}
inline int matrix_mdiv(matrix *a,const matrix b) {
  matrix d = matrix_dup(b);
  int ret = matrix_minv(&d) || matrix_mmul(a, d);
  matrix_free(&d);
  return ret;
}
void matrix_append_dstring(dstring *str,const matrix a) {
  dstring_append(str, "[%d, %d]{", a.cols, a.rows);
  mat__foreachRow(&a,i) {
    dstring_append_char(str, '{');
    mat__foreachCol(&a,j) {
      if(j) dstring_append_char(str, ',');
      dstring_append(str, "%02.2f", mat__idx(&a, j, i));
    }
    dstring_append_char(str, '}');
  }
  dstring_append_char(str, '}');
}
