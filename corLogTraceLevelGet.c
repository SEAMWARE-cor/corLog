//
// FILE            corLogTraceLevelGet.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdio.h>                            // snprintf

#include "corLog/corLogGlobals.h"             // corLogTraceLevels
#include "corLog/corLogTraceLevelGet.h"       // Own interface



// -----------------------------------------------------------------------------
//
// corLogTraceIsSet - check if a trace level is set
//
static inline int corLogTraceIsSet(int level)
{
  return (corLogTraceLevels[level / 32] & (1U << (level % 32))) != 0;
}



// -----------------------------------------------------------------------------
//
// corLogTraceLevelGet -
//
// Returns the current trace levels as a string (e.g. "5,10-45,101")
// The returned string is static - do not free it.
//
const char* corLogTraceLevelGet(void)
{
  static char  levelString[16 * 1024];        // room for the longest: every second level, 1600 numbers of up to four digits
  int          len  = 0;
  int          from = 0;

  levelString[0] = 0;

  while (from < 3200)
  {
    if (corLogTraceIsSet(from) == false)
    {
      ++from;
      continue;
    }

    int to = from;
    while ((to + 1 < 3200) && corLogTraceIsSet(to + 1))
      ++to;

    const char* separator = (len == 0)? "" : ",";

    if (from == to)
      len += snprintf(&levelString[len], sizeof(levelString) - len, "%s%d", separator, from);
    else
      len += snprintf(&levelString[len], sizeof(levelString) - len, "%s%d-%d", separator, from, to);

    from = to + 1;
  }

  return levelString;
}
