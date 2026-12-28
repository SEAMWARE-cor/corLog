//
// FILE            corLogTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#define _GNU_SOURCE                     // mkdtemp
#include <pthread.h>                    // pthread_mutex_lock
#include <stdio.h>                      // fopen, fread, snprintf
#include <stdlib.h>                     // mkdtemp, free
#include <string.h>                     // strstr, memset
#include <sys/wait.h>                   // waitpid
#include <unistd.h>                     // fork, unlink, dup2

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corLog/corLog.h"
#include "corLog/corLogRing.h"          // corLogRingInit, corLogRingCopy
#include "corLog/corLogTraceLevelCheck.h"
#include "corLog/corLogTraceLevelResetOne.h"
#include "corLog/version.h"

#include "mocks.h"                      // mallocMock, writevMock, pthread_mutex_lockMock


static char dir[64];
static char text[200000];


static const char* fileRead(const char* name)                           // of the test's directory; and gone
{
  char  path[128];
  FILE* fP;

  snprintf(path, sizeof(path), "%s/%s", dir, name);
  text[0] = 0;
  if ((fP = fopen(path, "r")) != NULL)
  {
    text[fread(text, 1, sizeof(text) - 1, fP)] = 0;
    fclose(fP);
    unlink(path);
  }
  return text;
}


static int logInit(const char* level, const char* traceLevels, bool verbose, bool fixme)
{
  if (dir[0] == 0)
  {
    strcpy(dir, "/tmp/corLogTest.XXXXXX");
    if (mkdtemp(dir) == NULL)
      return -2;
  }
  return corLogInit("t", dir, false, level, traceLevels, verbose, fixme);
}


static void logEnd(void)
{
  fileRead("t.log");
  fileRead("t.log.old");
  rmdir(dir);
}


static void everyType(void)
{
  corLogOut("dir/file.c", 12, "func", 'T', 7, "a %s", "trace");         // not COR_T: a release build has none
  COR_F("a %s", "fixme");
  COR_V("a %s", "verbose");
  COR_I("an %s", "info");
  corLogOut("file.c", 12, "func", 'V', -1, "a %s", "verbose");          // past the macro: the same test inside
  corLogOut("file.c", 12, "func", 'I', -1, "an %s", "info");
  corLogOut("file.c", 12, "func", 'F', -1, "a %s", "fixme");
  COR_I_ALWAYS("an %s", "always");
  COR_W("a %s", "warning");
  COR_E("an %s", "error");
}


static int lines(const char* s)
{
  int n = 0;

  for (; *s != 0; s++)
    n += (*s == '\n');
  return n;
}


COR_TEST(levels)
{
  struct { const char* level; const char* traces; bool verbose; bool fixme; int lines; } v[] = {
    { NULL,      NULL, false, false, 3  },
    { "ERR",     NULL, false, false, 3  },
    { "WARN",    NULL, false, false, 3  },
    { "INFO",    NULL, false, false, 5  },
    { "VERBOSE", NULL, false, false, 7  },
    { "TRACE",   NULL, false, false, 7  },
    { "WARN",    NULL, true,  false, 5  },
    { "WARN",    NULL, false, true,  5  },
    { "WARN",    "7",  false, false, 8  },
    { "WARN",    "8",  false, true,  9  }
  };

  for (unsigned int ix = 0; ix < sizeof(v) / sizeof(v[0]); ix++)
  {
    corLogTraceLevelSet(NULL, true);
    COR_CHECK_INT(logInit(v[ix].level, v[ix].traces, v[ix].verbose, v[ix].fixme), 0);
    everyType();
    COR_CHECK_INT(lines(fileRead("t.log")), v[ix].lines);
  }
  logEnd();
}


COR_TEST(theLine)
{
  int s;
  int ms;
  char rest[128];

  logInit(NULL, "7", false, false);
  corLogOut("/a/dir/file.c", 1234567, "func", 'W', -1, "%d%%", 5);
  fileRead("t.log");
  COR_CHECK_INT(sscanf(text, "W: %06d.%03d: %127[^\n]", &s, &ms, rest), 3);
  COR_CHECK_STR(rest, "file.c[1234567]: func: 5%");

  logInit(NULL, "7", false, false);
  corLogOut("file.c", 2147483647, "func", 'T', 7, "x");                 // more digits than any file has lines
  COR_CHECK(strstr(fileRead("t.log"), "file.c[2147483647]: func: x (T-7)\n") != NULL);
  logEnd();
}


#if defined(__linux__)    // mocks
static void* noMalloc(size_t size)
{
  (void) size;
  return NULL;
}


COR_TEST(longMessages)
{
  static char message[100001];

  memset(message, 'm', sizeof(message) - 1);
  for (int len = 1000; len <= 100000; len = (len < 1050) ? len + 1 : len * 10)
  {
    logInit(NULL, NULL, false, false);
    COR_W("%.*s", len, message);
    fileRead("t.log");
    COR_CHECK_INT(strspn(strchr(text, 'm'), "m"), len);
  }

  logInit(NULL, NULL, false, false);                                    // no memory for it: its beginning
  mallocMock = noMalloc;
  COR_W("%s", message);
  mallocMock = NULL;
  fileRead("t.log");
  COR_CHECK_INT(strspn(strchr(text, 'm'), "m"), 1023);
  COR_CHECK_INT(text[strlen(text) - 1], '\n');
  logEnd();
}
#endif  // mocks


COR_TEST(messageThatCannotBeFormatted)                                  // vsnprintf says -1
{
  wchar_t wide[] = { 0x110000 + 5, 0 };

  logInit(NULL, NULL, false, false);
  COR_W("%ls", wide);
  COR_CHECK_INT(lines(fileRead("t.log")), 1);
  logEnd();
}


COR_TEST(oldLogKept)
{
  logInit(NULL, NULL, false, false);
  COR_W("first");
  logInit(NULL, NULL, false, false);
  COR_W("second");
  COR_CHECK(strstr(fileRead("t.log"), "second") != NULL);
  COR_CHECK(strstr(fileRead("t.log.old"), "first") != NULL);
  logEnd();
}


COR_TEST(initErrors)
{
  COR_CHECK_INT(logInit("NOLEVEL", NULL, false, false), -1);
  COR_CHECK_INT(corLogInit("t", "/no/such/dir", false, NULL, NULL, false, false), -1);
  logEnd();
}


#if defined(__linux__)    // mocks
static int writes = 0;
static int fdV[8];

static ssize_t writevNoted(int fd, const struct iovec* v, int n)
{
  (void) v;
  (void) n;
  fdV[writes++ % 8] = fd;
  return -1;
}


COR_TEST(toTheScreen)
{
  logInit(NULL, NULL, false, false);
  corLogToScreen = true;
  writevMock = writevNoted;                                             // both writes fail: said on stderr
  COR_W("to both");
  COR_CHECK_INT(writes, 2);
  COR_CHECK_INT(fdV[0], corLogFd);
  COR_CHECK_INT(fdV[1], 1);

  writes = 0;
  COR_CHECK_INT(corLogInit("t", NULL, true, NULL, NULL, false, false), 0);
  COR_W("to stdout, once");
  COR_CHECK_INT(writes, 1);
  COR_CHECK_INT(corLogInit("t", "", true, NULL, NULL, false, false), 0);
  COR_CHECK_INT(corLogFd, 1);
  writevMock = NULL;
  logEnd();
}


static int noLock(pthread_mutex_t* mutexP)
{
  (void) mutexP;
  return 22;
}


COR_TEST(noLockNoLine)
{
  static char message[3000];

  memset(message, 'm', sizeof(message) - 1);
  logInit(NULL, NULL, false, false);
  pthread_mutex_lockMock = noLock;
  COR_W("short");
  COR_W("%s", message);
  pthread_mutex_lockMock = NULL;
  COR_CHECK_STR(fileRead("t.log"), "");
  logEnd();
}
#endif  // mocks


static int errorReturn(void)
{
  COR_RE(7, "an error");
}


static void voidErrorReturn(void)
{
  COR_RVE("an error");
}


COR_TEST(errorAndReturn)
{
  logInit(NULL, NULL, false, false);
  COR_CHECK_INT(errorReturn(), 7);
  voidErrorReturn();
  COR_CHECK_INT(lines(fileRead("t.log")), 2);
  logEnd();
}


static int exitOf(bool init)                                            // COR_X in a process of its own; its stderr in 'text'
{
  char path[128];
  int  status = 0;

  logInit(NULL, NULL, false, false);
  corLogInitDone = init;
  snprintf(path, sizeof(path), "%s/stderr", dir);
  fflush(stdout);

  pid_t pid = fork();
  if (pid == 0)
  {
    if (freopen(path, "w", stderr) == NULL)
      _exit(99);
    COR_W("before");
    COR_X(5, "over: %d", 5);
  }
  waitpid(pid, &status, 0);
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}


COR_TEST(xExits)
{
  COR_CHECK_INT(exitOf(true), 5);
  COR_CHECK_INT(lines(fileRead("t.log")), 2);
  COR_CHECK_STR(fileRead("stderr"), "");

  COR_CHECK_INT(exitOf(false), 5);                                      // before corLogInit: to stderr, and nothing else
  COR_CHECK_STR(fileRead("t.log"), "");
  COR_CHECK_STR(fileRead("stderr"), "X: over: 5\n");
  logEnd();
}


#if defined(__linux__)    // mocks
COR_TEST(ring)
{
  size_t len = 0;
  char*  p;

  logInit(NULL, NULL, false, false);
  COR_CHECK(corLogRingCopy(&len) == NULL);
  COR_CHECK(corLogRingInit(400) == true);
  COR_W("first");
  p = corLogRingCopy(&len);
  COR_CHECK_INT(len, strlen(p));
  COR_CHECK((strncmp(p, "20", 2) == 0) && (strstr(p, "first\n") != NULL));
  free(p);

  for (int ix = 0; ix < 200; ix++)
  {
    char last[16];

    COR_W("line %02d%.*s", ix, ix % 7, "xxxxxxx");
    snprintf(last, sizeof(last), "line %02d", ix);
    p = corLogRingCopy(&len);
    COR_CHECK((len <= 400) && (len == strlen(p)));
    COR_CHECK((strncmp(p, "20", 2) == 0) && (strstr(p, last) != NULL) && (p[len - 1] == '\n'));      // whole lines, the last one there
    free(p);
  }

  mallocMock = noMalloc;
  COR_CHECK(corLogRingCopy(&len) == NULL);
  COR_CHECK(corLogRingInit(100) == false);
  mallocMock = NULL;
  COR_CHECK(corLogRingInit(0) == true);
  COR_CHECK(corLogRingCopy(&len) == NULL);
  logEnd();
}
#endif  // mocks


COR_TEST(lineLongerThanTheRing)
{
  size_t len = 77;

  logInit(NULL, NULL, false, false);
  for (int size = 1; size < 60; size++)
  {
    corLogRingInit(size);
    COR_W("a line that is longer than the whole of the ring, which has only a few bytes");
    COR_W("another");
    char* p = corLogRingCopy(&len);
    COR_CHECK((len < 60) && (len == strlen(p)));
    free(p);
  }
  corLogRingInit(0);
  logEnd();
}


COR_TEST(traceLevels)
{
  corLogTraceLevelSet("5,10-12,100", true);
  COR_CHECK_STR(corLogTraceLevelGet(), "5,10-12,100");
  corLogTraceLevelSet("7", false);
  COR_CHECK_STR(corLogTraceLevelGet(), "5,7,10-12,100");
  corLogTraceLevelReset("11,100");
  COR_CHECK_STR(corLogTraceLevelGet(), "5,7,10,12");
  corLogTraceLevelReset("5-10");
  COR_CHECK_STR(corLogTraceLevelGet(), "12");
  corLogTraceLevelReset(NULL);
  corLogTraceLevelReset("");
  COR_CHECK_STR(corLogTraceLevelGet(), "12");
  corLogTraceLevelSet("", true);
  COR_CHECK_STR(corLogTraceLevelGet(), "");
  corLogTraceLevelSet("3,3198-3199", true);
  COR_CHECK_STR(corLogTraceLevelGet(), "3,3198-3199");
  corLogTraceLevelSet("3199", true);
  COR_CHECK_STR(corLogTraceLevelGet(), "3199");
  corLogTraceLevelSet("0-3199", true);
  COR_CHECK_STR(corLogTraceLevelGet(), "0-3199");

  COR_CHECK((corLogTraceLevelCheck(3199) == true) && (corLogTraceLevelCheck(3200) == false) && (corLogTraceLevelCheck(-1) == false));
  corLogTraceLevelResetOne(3199);
  COR_CHECK(corLogTraceLevelCheck(3199) == false);
}


COR_TEST(traceLevelsOutOfRange)
{
  corLogTraceLevelSet("", true);
  corLogTraceLevelSetOne(3200);
  corLogTraceLevelSetOne(-1);
  corLogTraceLevelSetOne(-40);
  COR_CHECK_STR(corLogTraceLevelGet(), "");
  corLogTraceLevelSet("3190-2147483647", true);                         // to the last there is, and done
  COR_CHECK_STR(corLogTraceLevelGet(), "3190-3199");
  corLogTraceLevelResetOne(3200);
  corLogTraceLevelResetOne(-1);
  corLogTraceLevelReset("3195-2147483647");
  COR_CHECK_STR(corLogTraceLevelGet(), "3190-3194");
}


COR_TEST(everySecondLevel)                                              // the longest text there is
{
  corLogTraceLevelSet("", true);
  for (int level = 1; level < 3200; level += 2)
    corLogTraceLevelSetOne(level);

  const char* s     = corLogTraceLevelGet();
  int         items = 1;

  for (const char* p = s; *p != 0; p++)
    items += (*p == ',');
  COR_CHECK_INT(items, 1600);
  COR_CHECK_STR(&s[strlen(s) - 10], ",3197,3199");
}


COR_TEST(levelStringTooLong)                                            // cut after its last whole item
{
  char levels[700] = "";

  for (int ix = 0; ix < 130; ix++)
    strcat(levels, "1000,");
  strcat(levels, "2000");
  corLogTraceLevelSet(levels, true);
  COR_CHECK_STR(corLogTraceLevelGet(), "1000");
  corLogTraceLevelSet("2000", false);
  corLogTraceLevelReset(levels);
  COR_CHECK_STR(corLogTraceLevelGet(), "2000");

  memset(levels, '1', 600);
  levels[600] = 0;
  corLogTraceLevelSet(levels, false);
  corLogTraceLevelReset(levels);
  COR_CHECK_STR(corLogTraceLevelGet(), "2000");
}


COR_TEST(version)
{
  COR_CHECK_STR(corLogVersion, CORLOG_VERSION);
}
