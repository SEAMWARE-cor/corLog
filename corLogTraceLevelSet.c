//
// FILE            corLogTraceLevelSet.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2024 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                           // strncpy, strchr, strrchr, strlen, memset
#include <stdlib.h>                           // atoi
#include <stdbool.h>                          // bool

#include "corBase/corMacros.h"                // COR_VEC_SIZE
#include "corLog/corLogGlobals.h"             // corLogTraceLevels
#include "corLog/corLogTraceLevelSetOne.h"    // corLogTraceLevelSetOne
#include "corLog/corLogTraceLevelSet.h"       // Own interface



// -----------------------------------------------------------------------------
//
// corLogTraceLevelSet -
//
void corLogTraceLevelSet(const char* levelString, bool replace)
{
  int   levelMax = COR_VEC_SIZE(corLogTraceLevels) * 32 - 1;
  char  levels[512];
  char* levelsP = levels;

  if (replace == true)
    memset(corLogTraceLevels, 0, sizeof(corLogTraceLevels));

  if ((levelString == NULL) || (*levelString == 0))
    return;

  //
  // Copied whole, or cut after its last complete item: strncpy alone leaves the buffer unterminated for a string
  // of 511 bytes or more, and a cut inside a number names another level ("...,403" cut to "...,4")
  //
  strncpy(levels, levelString, sizeof(levels) - 1);
  levels[sizeof(levels) - 1] = 0;

  if (strlen(levelString) >= sizeof(levels))
  {
    char* lastComma = strrchr(levels, ',');

    if (lastComma == NULL)
      return;                                 // one item longer than the buffer: no level in it

    *lastComma = 0;
  }

  while (1)
  {
    char* start = levelsP;

    // Find comma
    char* commaP = strchr(start, ',');
    if (commaP != NULL)
    {
      *commaP = 0;
      levelsP = &commaP[1];  // For the next loop
    }

    // Is it a number of a range?
    int   from    = 0;
    int   to      = 0;
    char* hyphenP = strchr(start, '-');

    if (hyphenP == NULL)
    {
      from = atoi(start);
      to   = from;
    }
    else
    {
      *hyphenP = 0;
      from     = atoi(start);
      to       = atoi(&hyphenP[1]);
    }

    if (to > levelMax)                        // "0-2147483647" is every level there is, not two billion calls
      to = levelMax;

    for (int ix = from; ix <= to; ix++)
    {
      corLogTraceLevelSetOne(ix);
    }

    if (commaP == NULL)
      break;
  }
}
