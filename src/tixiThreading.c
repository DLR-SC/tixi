/*
* Copyright (C) 2026 German Aerospace Center (DLR/SC)
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
*     http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*/

#include "tixiThreading.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

/* slim reader/writer locks and one-time initialization are available since Windows Vista */
static SRWLOCK documentListLock = SRWLOCK_INIT;
static INIT_ONCE initOnce = INIT_ONCE_STATIC_INIT;

void tixiDocumentListLockRead(void)
{
  AcquireSRWLockShared(&documentListLock);
}

void tixiDocumentListUnlockRead(void)
{
  ReleaseSRWLockShared(&documentListLock);
}

void tixiDocumentListLockWrite(void)
{
  AcquireSRWLockExclusive(&documentListLock);
}

void tixiDocumentListUnlockWrite(void)
{
  ReleaseSRWLockExclusive(&documentListLock);
}

typedef struct {
  void (*function)(void);
} InitFunctionWrapper;

static BOOL CALLBACK callInitFunction(PINIT_ONCE initOnceParam, PVOID parameter, PVOID* context)
{
  (void) initOnceParam;
  (void) context;
  ((InitFunctionWrapper*) parameter)->function();
  return TRUE;
}

void tixiCallOnce(void (*initFunction)(void))
{
  InitFunctionWrapper wrapper;
  wrapper.function = initFunction;
  InitOnceExecuteOnce(&initOnce, callInitFunction, &wrapper, NULL);
}

#else /* POSIX */

#include <pthread.h>

static pthread_rwlock_t documentListLock = PTHREAD_RWLOCK_INITIALIZER;
static pthread_once_t initOnce = PTHREAD_ONCE_INIT;

void tixiDocumentListLockRead(void)
{
  pthread_rwlock_rdlock(&documentListLock);
}

void tixiDocumentListUnlockRead(void)
{
  pthread_rwlock_unlock(&documentListLock);
}

void tixiDocumentListLockWrite(void)
{
  pthread_rwlock_wrlock(&documentListLock);
}

void tixiDocumentListUnlockWrite(void)
{
  pthread_rwlock_unlock(&documentListLock);
}

void tixiCallOnce(void (*initFunction)(void))
{
  pthread_once(&initOnce, initFunction);
}

#endif
