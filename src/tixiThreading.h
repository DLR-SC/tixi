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

/**
 * @file tixiThreading.h
 * @brief Minimal, platform independent synchronization primitives used to protect
 *        TiXI's global state (the list of open documents) against concurrent access.
 *
 * The platform specific code lives in tixiThreading.c, so that system headers like
 * windows.h are not pulled into the rest of the library.
 */

#ifndef TIXI_THREADING_H
#define TIXI_THREADING_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Acquires the lock of the document list for reading (shared).
 *
 * Multiple threads may hold the read lock at the same time. The lock is not recursive.
 */
void tixiDocumentListLockRead(void);

/** @brief Releases a lock acquired with tixiDocumentListLockRead */
void tixiDocumentListUnlockRead(void);

/**
 * @brief Acquires the lock of the document list for writing (exclusive).
 *
 * The lock is not recursive.
 */
void tixiDocumentListLockWrite(void);

/** @brief Releases a lock acquired with tixiDocumentListLockWrite */
void tixiDocumentListUnlockWrite(void);

/**
 * @brief Calls initFunction exactly once during the lifetime of the process.
 *
 * Concurrent callers block until the first call of initFunction has returned.
 * Only a single init function is supported: every call must pass the same function.
 */
void tixiCallOnce(void (*initFunction)(void));

#ifdef __cplusplus
}
#endif

#endif /* TIXI_THREADING_H */
