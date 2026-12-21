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
 * Tests that different documents can be used concurrently from different threads (issue #284).
 * Assertions are only evaluated in the main thread, the worker threads just collect results.
 */

#include "test.h" // Brings in the GTest framework
#include "tixi.h"

#include <set>
#include <string>
#include <thread>
#include <vector>

namespace
{

const int nThreads = 8;
const int nDocumentsPerThread = 1000;

std::string documentContent(int id)
{
    return "<root><id>" + std::to_string(id) + "</id></root>";
}

// returns the id stored in the document, or -1 on error
int readId(TixiDocumentHandle handle)
{
    char* text = NULL;
    if (tixiGetTextElement(handle, "/root/id", &text) != SUCCESS) {
        return -1;
    }
    return std::stoi(text);
}

// runs f(threadIndex) on nThreads threads and waits for all of them
template <typename Function>
void runInParallel(Function f)
{
    std::vector<std::thread> threads;
    for (int t = 0; t < nThreads; ++t) {
        threads.emplace_back(f, t);
    }
    for (auto& thread : threads) {
        thread.join();
    }
}

} // namespace

TEST(thread_safety, open_read_close_in_separate_phases)
{
    // keep all documents open at the same time: the longer the list of open
    // documents, the larger the window for races in the list handling
    std::vector<std::vector<TixiDocumentHandle>> handles(nThreads, std::vector<TixiDocumentHandle>(nDocumentsPerThread, -1));
    std::vector<std::vector<ReturnCode>> openResults(nThreads, std::vector<ReturnCode>(nDocumentsPerThread, FAILED));

    runInParallel([&](int t) {
        for (int i = 0; i < nDocumentsPerThread; ++i) {
            std::string content = documentContent(t * nDocumentsPerThread + i);
            openResults[t][i] = tixiImportFromString(content.c_str(), &handles[t][i]);
        }
    });

    std::set<TixiDocumentHandle> uniqueHandles;
    for (int t = 0; t < nThreads; ++t) {
        for (int i = 0; i < nDocumentsPerThread; ++i) {
            ASSERT_EQ(SUCCESS, openResults[t][i]);
            uniqueHandles.insert(handles[t][i]);
        }
    }
    ASSERT_EQ(static_cast<size_t>(nThreads * nDocumentsPerThread), uniqueHandles.size());

    // each thread reads the documents opened by another thread
    std::vector<std::vector<int>> ids(nThreads, std::vector<int>(nDocumentsPerThread, -1));
    runInParallel([&](int t) {
        int other = (t + 1) % nThreads;
        for (int i = 0; i < nDocumentsPerThread; ++i) {
            ids[other][i] = readId(handles[other][i]);
        }
    });

    for (int t = 0; t < nThreads; ++t) {
        for (int i = 0; i < nDocumentsPerThread; ++i) {
            ASSERT_EQ(t * nDocumentsPerThread + i, ids[t][i]);
        }
    }

    std::vector<std::vector<ReturnCode>> closeResults(nThreads, std::vector<ReturnCode>(nDocumentsPerThread, FAILED));
    runInParallel([&](int t) {
        for (int i = 0; i < nDocumentsPerThread; ++i) {
            closeResults[t][i] = tixiCloseDocument(handles[t][i]);
        }
    });

    for (int t = 0; t < nThreads; ++t) {
        for (int i = 0; i < nDocumentsPerThread; ++i) {
            ASSERT_EQ(SUCCESS, closeResults[t][i]);
        }
    }
}

TEST(thread_safety, open_read_close_interleaved)
{
    // every thread keeps a few documents open, while continuously opening, reading and closing others
    const int nKeptOpen = 50;
    std::vector<int> errors(nThreads, 0);

    runInParallel([&](int t) {
        std::vector<TixiDocumentHandle> keptOpen;
        for (int i = 0; i < nDocumentsPerThread; ++i) {
            int id = t * nDocumentsPerThread + i;
            std::string content = documentContent(id);
            TixiDocumentHandle handle = -1;
            if (tixiImportFromString(content.c_str(), &handle) != SUCCESS || readId(handle) != id) {
                errors[t]++;
            }
            if (i < nKeptOpen) {
                keptOpen.push_back(handle);
            }
            else if (tixiCloseDocument(handle) != SUCCESS) {
                errors[t]++;
            }
        }
        for (int i = 0; i < nKeptOpen; ++i) {
            if (readId(keptOpen[i]) != t * nDocumentsPerThread + i || tixiCloseDocument(keptOpen[i]) != SUCCESS) {
                errors[t]++;
            }
        }
    });

    for (int t = 0; t < nThreads; ++t) {
        EXPECT_EQ(0, errors[t]) << "in thread " << t;
    }
}
