// --------------------------------------------------------------------------
// OrderProcessor.h
// --------------------------------------------------------------------------
// Spawns and manages concurrent worker threads for order processing.
//
// Threading Model: Fork-Join
//   FORK:  processAllOrders() creates N std::thread objects.
//   WORK:  Each thread runs workerThread() independently.
//   JOIN:  Main thread calls join() on every thread.
//
// Ownership:
//   Holds a REFERENCE to Inventory (does not own it).
//   A reference ensures all threads share the same inventory.
// --------------------------------------------------------------------------

#ifndef ORDERPROCESSOR_H
#define ORDERPROCESSOR_H

#include <vector>
#include <thread>
#include "Inventory.h"

// -- Named constants --
namespace ThreadConfig {
    const int MIN_THREADS     = 5;
    const int MIN_PER_THREAD  = 4;
    const int MIN_QTY         = 1;
    const int MAX_QTY         = 10;
    const int MIN_SLEEP_MS    = 30;
    const int MAX_SLEEP_MS    = 150;
    const int SEED_OFFSET     = 1000;
    const int SUMMARY_WIDTH   = 60;
}

class OrderProcessor {
private:
    Inventory& inventory;
    int        numThreads;
    int        ordersPerThread;

public:
    OrderProcessor(Inventory& inv,
                   int threads   = ThreadConfig::MIN_THREADS,
                   int perThread = ThreadConfig::MIN_PER_THREAD);
    ~OrderProcessor();

    void processAllOrders();

    // -- Static: runs on each spawned thread --
    static void workerThread(Inventory& inv,
                             int threadNum,
                             int numOrders);
};

#endif
