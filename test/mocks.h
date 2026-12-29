#ifndef CORLOG_TEST_MOCKS_H_
#define CORLOG_TEST_MOCKS_H_

//
// FILE            mocks.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// The functions that a test can replace - see COR_MOCK in corBase/corUnitTest.h. One line each: the makefile reads them.
//
#include <pthread.h>                    // pthread_mutex_t
#include <stddef.h>                     // size_t
#include <sys/types.h>                  // ssize_t
#include <sys/uio.h>                    // struct iovec

#include "corBase/corUnitTest.h"        // COR_MOCK

COR_MOCK(void*, malloc, (size_t size), (size))
COR_MOCK(void*, calloc, (size_t n, size_t size), (n, size))
COR_MOCK(void*, realloc, (void* p, size_t size), (p, size))
COR_MOCK(ssize_t, writev, (int fd, const struct iovec* v, int n), (fd, v, n))
COR_MOCK(int, pthread_mutex_lock, (pthread_mutex_t* mutexP), (mutexP))

#endif  // CORLOG_TEST_MOCKS_H_
