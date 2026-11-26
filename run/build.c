// #define NOBDEBUG "-ggdb", 
#define NOBDEF extern
#define NOB_NO_ECHO
// https://raw.githubusercontent.com/tsoding/ht.h/refs/heads/main/ht.h
#define HT_IMPLEMENTATION
#include "ht.h"
// https://raw.githubusercontent.com/tsoding/nob.h/refs/heads/main/nob.h
#define NOB_IMPLEMENTATION
#include "nob.h"
#include "nob_extra.h"

#include "config.h"
#include "info.h"

#define  BIN_DIR         "bin"
#define  TEST_DIR        BIN_DIR"/tests"
#define  BENCHMARK_DIR   BIN_DIR"/benchmark"
#define  OBJ_DIR         BIN_DIR"/obj"
#define  DATA_DIR        BIN_DIR"/data"

typedef enum {
  CObjLevel_Lab        = 0,
  CObjLevel_Test       = 1,
  CObjLevel_Benchmark  = 2,
} CObjLevel;
typedef enum {
  ActionFlags_None       =      0,
  ActionFlags_ForceBuild = 1 << 0,
  ActionFlags_DebugRun   = 1 << 1,
} ActionFlags;

typedef struct {
  const char *src;
  File_Paths deps;
} File_Src;

#define COMMON_SRCS "main/common.c", "main/array/dstring.c"
#define PROF_SRCS "benchmark/util/profiling.c", "benchmark/util/contask.c"
static const struct {
  const char *name, **srcs;
} lab_set[] = {{
  .name = "hello",
  .srcs = CLIT(const char *[]){
    COMMON_SRCS,
    "lab/hello.c",
    NULL
  },
}}, test_set[] = {{
  .name = "complex",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS,
    "main/math/complex.c",
    "test/math/complex.c",
    NULL
  },
}, {
  .name = "matrix",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS,
    "main/math/matrix.c",
    "test/math/matrix.c",
    NULL
  },
}, {
  .name = "bigInteger",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS,
    "main/math/bigInteger.c",
    "test/math/bigInteger.c",
    NULL
  },
}, {
  .name = "sort",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS,
    "main/algorithm/sort.c",
    "test/algorithm/sort.c",
    NULL
  },
}, {
  .name = "hash",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS,
    "main/algorithm/hash.c",
    "test/algorithm/hash.c",
    NULL
  },
}, {
  .name = "image",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS,
    "main/algorithm/hash.c",
    "main/stb/local.c",
    "main/stb/zlib.c",
    "main/stb/image_read.c",
    "main/stb/image_write.c",
    "test/codec/image.c",
    NULL
  },
}}, benchmark_set[] = {{
  .name = "bigInteger",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS, PROF_SRCS,
    "main/math/bigInteger.c",
    "benchmark/math/bigInteger.c",
    NULL
  },
}, {
  .name = "sort",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS, PROF_SRCS,
    "main/algorithm/sort.c",
    "benchmark/algorithm/sort.c",
    NULL
  },
}, {
  .name = "rayTracing",
  .srcs = CLIT(const char *[]) {
    COMMON_SRCS, PROF_SRCS,
    "main/math/mathobj.c",
    "main/math/color.c",
    "main/algorithm/hash.c",
    "main/stb/zlib.c",
    "main/stb/local.c",
    "main/stb/image_write.c",
    "benchmark/render/rayTracing.c",
    NULL
  },
}};
#undef COMMON_SRCS
#undef PROF_SRCS


typedef struct {
  const char **items;
  size_t count, capacity;
} Task;
static String_Builder _sb = {0}; // global string builder
static Cmd cmd;
static Procs procs;
static int actionFlags;
const char *root = NULL;
static bool event_help     (Task *t) {
  UNUSED(t);
  _sb.count = 0;
  if (read_entire_file(temp_sprintf("%s/help.txt", root), &_sb)) {
    nob_log (NOB_ERROR, "%s", _sb.items);
  } else {
    nob_log (NOB_ERROR, "cannot find help.txt on build workspace.");
  }
  return true;
}
static bool event_info     (Task *t) { UNUSED(t); printf (info_msg); return true; }
static bool event_clean    (Task*);
static bool event_status   (Task*);
static bool event_lab      (Task*);
static bool event_test     (Task*);
static bool event_benchmark(Task*);

typedef bool (*eaction)(Task*);
static const struct {
  const char *name;
  eaction eact;
} events[] = {{
  .name = "help",
  .eact = event_help,
},{
  .name = "info",
  .eact = event_info,
},{
  .name = "clean",
  .eact = event_clean,
},{
  .name = "status",
  .eact = event_status,
},{
  .name = "lab",
  .eact = event_lab,
},{
  .name = "test",
  .eact = event_test,
},{
  .name = "benchmark",
  .eact = event_benchmark,
}};
// root function
static bool exec_run(const char *);
static int  obj_compile(const char*);
static bool exec_compile(const char*, const char**, const CObjLevel);
static bool walk_dir_cleanup(Walk_Entry entry) { return delete_file(entry.path); }

int main(int argc, char **argv) {
  root = temp_dir_name(argv[0]);
  size_t tempP = temp_save();
  GO_REBUILD_URSELF_PLUS(argc, argv,
   temp_sprintf("%s/nob.h", root), 
   temp_sprintf("%s/nob_extra.h", root),
   temp_sprintf("%s/config.h", root)
  );
  temp_rewind(tempP);
  shift(argv, argc);
  Task task = {0};
  da_reserve(&task, argc - 1);
  for (;argc;shift(argv, argc)) {
    if (*(*argv) != '-') {
      da_append(&task, *argv);
      continue;
    }
    if (*(*argv + 1) == '-') {
      // double dash flags
      String_View arg = nob_sv_from_cstr(*argv);
      actionFlags |=
        ActionFlags_DebugRun * nob_sv_eq(arg, SVLIT("--debug")) |
        ActionFlags_ForceBuild * nob_sv_eq(arg, SVLIT("--build"));
    } else {
      // single dash flags
      for (const char *ar = *argv; *(++ar); ) {
        switch (*ar) {
          case 'd': actionFlags |= ActionFlags_DebugRun; break;
          case 'b': actionFlags |= ActionFlags_ForceBuild; break;
          default: break;
        }
      }
    }
  }
  int ret = EXIT_FAILURE;
  size_t i = 0, j = 0;
  tempP = temp_save();
  if (task.count) {
    for (i = 0, j = ARRAY_LEN(events); (i < j); ++i) {
      if (!strcmp(da_first(&task), events[i].name)) {
        da_remove_first_item(&task);
        break;
      }
    }
  }
  if (((i < j) && !events[i].eact(&task))) {
    nob_log(NOB_ERROR, "%s command failure.\n", da_first(&task));
  } else if (i >= j) {
    if (j) nob_log(NOB_ERROR, "%s command doesn't exists.\n", da_first(&task));
    else nob_log(NOB_ERROR, "at least give a command.\n");
    event_help (NULL);
  } else ret = EXIT_SUCCESS;
  temp_rewind(tempP);
  da_free(task);
  da_free(procs);
  da_free(cmd);
  sb_free(_sb);
  return ret;
}

static bool event_clean(Task *task) {
  size_t i, j;
  int clean;
  if (task->count) {
    clean = 0;
    while (task->count) {
      if (!strcmp(da_first(task), "test")) {
        clean |= 1;
      } else if (!strcmp(da_first(task), "benchmark")) {
        clean |= 2;
      } else {
        nob_log(NOB_ERROR, "unknow group of %s to clean.", da_first(task));
      }
      da_remove_first_item(task);
    }
  } else clean = 3;
  switch (clean) {
    default: return false;
    case 1: 
      if (!file_exists(TEST_DIR))
        nob_log(NOB_INFO, "Binary test file wasn't exists.");
      else if (walk_dir(TEST_DIR, walk_dir_cleanup, .post_order = true))
        nob_log(NOB_INFO, "Cleanup binary test walk is suceed.");
      else
        nob_log(NOB_ERROR, "Cleanup binary test walk is error.");
      break;
    case 2: 
      if (!file_exists(BENCHMARK_DIR))
        nob_log(NOB_INFO, "Binary benchmark file wasn't exists.");
      else if (walk_dir(BENCHMARK_DIR, walk_dir_cleanup, .post_order = true))
        nob_log(NOB_INFO, "Cleanup binary benchmark walk is suceed.");
      else
        nob_log(NOB_ERROR, "Cleanup binary benchmark walk is error.");
      break;
    case 3:
      if (!file_exists(BIN_DIR))
        nob_log(NOB_INFO, "Binary file wasn't exists.");
      else if (walk_dir(BIN_DIR, walk_dir_cleanup, .post_order = true))
        nob_log(NOB_INFO, "Cleanup walk is suceed.");
      else
        nob_log(NOB_ERROR, "Cleanup walk is error.");
      break;
  }
  return true;
}
static bool event_status(Task *task) {
  size_t i, j;
  int status;
  if (task->count) {
    status = 0;
    while (task->count) {
      if (!strcmp(da_first(task), "test")) {
        status |= 1;
      } else if (!strcmp(da_first(task), "benchmark")) {
        status |= 2;
      }
      da_remove_first_item(task);
    }
  } else status = 3;
  j = temp_save();
  if (status & 1) {
    nob_log(NOB_INFO, "Execution status tests!");
    for (i = 0; i < ARRAY_LEN(test_set); ++i) {
      const char *epath = temp_sprintf(TEST_DIR"/%s", test_set[i].name);
      nob_log(NOB_INFO, "%s is\t%sPASSED\033[0m", test_set[i].name, file_exists(epath) ? "\033[32m" : "\033[31mnot ");
    }
  }
  if (status & 2) {
    nob_log(NOB_INFO, "Execution status benchmark!");
    for (i = 0; i < ARRAY_LEN(benchmark_set); ++i) {
      const char *epath = temp_sprintf(BENCHMARK_DIR"/%s", benchmark_set[i].name);
      nob_log(NOB_INFO, "%s is\t%sPASSED\033[0m", benchmark_set[i].name, file_exists(epath) ? "\033[32m" : "\033[31mnot ");
    }
  }
  temp_rewind(j);
  return true;
}
static bool event_lab(Task *task) {
  size_t i, j;
  bool result;
  if (!task->count) {
    nob_log(NOB_INFO, "Compile & running All Lab");
    result = true;
    for (i = 0; result && (i < ARRAY_LEN(lab_set)); ++i) {
      j = temp_save();
      nob_log(NOB_INFO, "Compile & running %s",lab_set[i].name);
      const char *out = temp_sprintf(BIN_DIR"/%s",lab_set[i].name);
      result = exec_compile(out, lab_set[i].srcs, CObjLevel_Lab) && exec_run(out) && delete_file(out);
      temp_rewind(j);
    }
  } else {
    for (i = 0; i < ARRAY_LEN(lab_set); ++i)
      if (!strcmp(da_first(task),lab_set[i].name))
        break;
    if (i < ARRAY_LEN(lab_set)) {
      nob_log(NOB_INFO, "Compile & running %s",lab_set[i].name);
      const char *out = temp_sprintf(BIN_DIR"/lab/%s",lab_set[i].name);
      result = exec_compile(out, lab_set[i].srcs, CObjLevel_Lab) && exec_run(out) && delete_file(out);
    } else {
      nob_log(NOB_ERROR, "Unknown lab task of %s", da_first(task));
      result = false;
    }
  }
  return result;
}
static bool event_test(Task *task) {
  size_t i, j;
  bool result;
  if (!task->count) {
    nob_log(NOB_INFO, "Compile & running All Tests");
    result = true;
    for (i = 0; result && (i < ARRAY_LEN(test_set)); ++i) {
      j = temp_save();
      nob_log(NOB_INFO, "Compile & running %s", test_set[i].name);
      const char *out = temp_sprintf(TEST_DIR"/%s", test_set[i].name);
      result &= exec_compile(out, test_set[i].srcs, CObjLevel_Test) && exec_run(out);
      temp_rewind(j);
    }
  } else {
    for (i = 0; i < ARRAY_LEN(test_set); ++i)
      if (!strcmp(da_first(task), test_set[i].name))
        break;
    if (i < ARRAY_LEN(test_set)) {
      nob_log(NOB_INFO, "Compile & running %s", test_set[i].name);
      const char *out = temp_sprintf(TEST_DIR"/%s", test_set[i].name);
      result = exec_compile(out, test_set[i].srcs, CObjLevel_Test) && exec_run(out);
    } else {
      nob_log(NOB_ERROR, "Unknown test of %s", da_first(task));
    }
  }
  return result;
}
static bool event_benchmark(Task *task) {
  size_t i, j;
  bool result;
  if (!task->count) {
    nob_log(NOB_INFO, "Compile & running All Tests");
    result = true;
    for (i = 0; result && (i < ARRAY_LEN(benchmark_set)); ++i) {
      nob_log(NOB_INFO, "Compile & running %s", benchmark_set[i].name);
      j = temp_save();
      const char *out = temp_sprintf(BENCHMARK_DIR"/%s", benchmark_set[i].name);
      result &= exec_compile(out, benchmark_set[i].srcs, CObjLevel_Benchmark) && exec_run(out);
      temp_rewind(j);
    }
  } else {
    for (i = 0; i < ARRAY_LEN(benchmark_set); ++i) {
      if (!strcmp(da_first(task), benchmark_set[i].name)) {
        break;
      }
    }
    if (i < ARRAY_LEN(benchmark_set)) {
      nob_log(NOB_INFO, "Compile & running %s", benchmark_set[i].name);
      const char *out = temp_sprintf(BENCHMARK_DIR"/%s", benchmark_set[i].name);
      result = exec_compile(out, benchmark_set[i].srcs, CObjLevel_Benchmark) && exec_run(out);
    } else {
      nob_log(NOB_ERROR, "Unknown benchmark of %s", da_first(task));
    }
  }
  return result;
}

static bool exec_run(const char *exec) {
  if (actionFlags & ActionFlags_DebugRun) {
#ifdef __linux__
    cmd_append(&cmd, "gdb");
#else                   
    nob_log(NOB_INFO, "how to debug on other platform? just run without debug");
#endif
  }
  // cmd timing start
  int64_t nt = nanos_since_unspecified_epoch();
  cmd_append(&cmd, exec);
  if (!cmd_run(&cmd)) {
    delete_file(exec);
    return false;
  }
  // cmd timimg end
  char ut[2];
  long double cal = nanos_unit(nanos_since_unspecified_epoch() - nt, ut, ut + 1);
  nob_log(NOB_INFO, "time passed : %06.2Lf%s", cal, ut);
#ifdef __linux__
  if (actionFlags & ActionFlags_DebugRun)
    delete_file(exec);
#endif
  return true;
}
static bool exec_compile(const char *out, const char **srcs, const CObjLevel olvl) {
  size_t point = temp_save(), pointObj, i, j, k;
  static File_Paths fp;
  // exec need rebuild ?
  bool rebuild = !file_exists(out);
  int build;
  for(i = 0; srcs[i]; ++i) {
    pointObj = temp_save();
    const char *const iobj = srcs[i];
    const char *oobj = temp_sprintf(OBJ_DIR"/%s.o", iobj);
    build = actionFlags & ActionFlags_ForceBuild;
    if (build < 1) build = !file_exists(oobj);
    if (build < 1) {
      // load dependencies
      const char *depen_file = temp_sprintf(OBJ_DIR"/%s.d", iobj);
      _sb.count = 0;
      if (file_exists(depen_file) && read_entire_file(depen_file, &_sb)) {
        fp.count = 0;
        String_View sv = sb_to_sv(_sb);
        String_View src = sv_chop_by_delim(&sv, ':');
        for (j = 0; (j < sv.count); ++j) {
          if (!sv.data[j] || isspace(sv.data[j]) || (sv.data[j] == '\\'))
            continue;
          for (k = j + 1; (k < sv.count) && (
              !isspace(sv.data[k]) &&
              (sv.data[k] != '\\') &&
              sv.data[k]
            ); ++k) ;
          da_append(&fp, nob_temp_strndup(sv.data + j, k - j));
          j = k;
        }
        build = needs_rebuild(oobj, fp.items, fp.count);
        da_free(fp);
      }
      // compile it anyway
    }
    if (build > 0) build = 1 - 2 * !mkdir_rec(temp_dir_name(oobj));
    if (build > 0) {
      // build == 1, let's build
      // create obj file
      char *ext = temp_file_ext(iobj);
      if (!strcmp(ext, ".c")) {
#ifdef _MSC_VER
#   if defined(__clang__)
        cmd_append(&cmd, "clang-cl.exe");
#   else
        cmd_append(&cmd, "cl.exe");
#   endif
        cmd_append(&cmd, "/c", "/W4", "/WX", "/nologo", "/std:c23", "/I.\\main");
        cmd_append(&cmd, nob_temp_sprintf("/Fe:%s", oobj), nob_temp_sprintf("/Fo:%s", oobj), iobj);
#   ifdef FAST_MATH
        cmd_append(&cmd, "/fp:fast", "/DFASTER_MATH");
#   endif
#   ifdef NO_STDMATH
        cmd_append(&cmd, "/DNO_STDMATH");
#   endif
#else
#   ifdef __clang__
        cmd_append(&cmd, "clang");
#   elif defined(__GNUC__)
        cmd_append(&cmd, "gcc");
#   else
#      error("Unknown compiler?")
#   endif
        cmd_append(&cmd, "-c", "-MMD", "-std=c23", "-Werror", "-Wall", "-I./main");
        cmd_append(&cmd, "-o", oobj, iobj);
#   ifdef FAST_MATH
        cmd_append(&cmd, "-ffast-math", "-DFASTER_MATH");
#   endif
#   ifdef NO_STDMATH
        cmd_append(&cmd, "-DNO_STDMATH");
#   endif
#endif
        switch (olvl) {
          case CObjLevel_Lab:
#ifdef _MSC_VER
            cmd_append(&cmd, "/I.\\lab");
#else                 
            cmd_append(&cmd, "-I./lab");
#endif
          case CObjLevel_Test:
#ifdef _MSC_VER
            cmd_append(&cmd, "/Od", "/Zi", "/I.\test");
#else                 
            cmd_append(&cmd, "-O0", "-ggdb", "-I./test");
#endif
            break;
          case CObjLevel_Benchmark:
#ifdef _MSC_VER
            cmd_append(&cmd, "/O3", "/I.\\test", "/I.\\benchmark");
#else
            cmd_append(&cmd, "-O3", "-I./test", "-I./benchmark");
#endif
            break;
          default:
            nob_log(NOB_ERROR, "CObject must be compile at below 3 level");
            break;
        }
      } else {
        nob_log(NOB_ERROR, "not ready to compile %s file", ext);
        build = -1;
      }
      if (build > 0) build = 1 - 2 * !cmd_run(&cmd, .async = &procs);
    }
    temp_rewind(pointObj);
    if (build < 0) {
      nob_log(NOB_ERROR, "make objs %s for executable %s is fail", srcs[i], oobj);
      if (!procs_flush(&procs))
        nob_log(NOB_ERROR, "fail procs compile %s", oobj);
      return false;
    }
    rebuild = rebuild || !!build;
  }
  if (!rebuild) return true;
  if (!mkdir_rec(temp_dir_name(out))) return false;
  // Wait on all the async processes to finish and reset procs dynamic array to 0
  if (!procs_flush(&procs)) {
    nob_log(NOB_ERROR, "fail procs compile %s", out);
    return false;
  }
#ifdef _MSC_VER
#   if defined(__clang__)
  cmd_append(&cmd, "clang-cl.exe");
#   else
  cmd_append(&cmd, "cl.exe");
#   endif
#else
#   ifdef __clang__
  cmd_append(&cmd, "clang");
#   elif defined(__GNUC__)
  cmd_append(&cmd, "gcc");
#   else
#      error("Unknown compiler?")
#   endif
#endif
  // append objs file
  for(i = 0; srcs[i]; ++i)
    da_append(&cmd, temp_sprintf(OBJ_DIR"/%s.o", srcs[i]));
#ifdef _MSC_VER
  cmd_append(&cmd, nob_temp_sprintf("/Fe:%s", out), nob_temp_sprintf("/Fo:%s", out), "/lc");
#   ifndef FAST_MATH
  cmd_append(&cmd, "/lm");
#   endif
#else
  cmd_append(&cmd, "-o", out, "-lc");
#   ifndef FAST_MATH
  cmd_append(&cmd, "-lm");
#   endif
#endif
  switch (olvl) {
    default:
    case CObjLevel_Lab:
    case CObjLevel_Test:
      break;
    case CObjLevel_Benchmark:
#ifdef _MSC_VER
#   error(Thread on windows)
#else
      cmd_append(&cmd, "-lpthread");
#endif
      break;
  }
  temp_rewind(point);
  return cmd_run(&cmd);
}



