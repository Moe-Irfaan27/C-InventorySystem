// --------------------------------------------------------------------------
// OrderProcessor.cpp
// --------------------------------------------------------------------------
// Multi-threaded order processing implementation.
//
// workerThread():
//   - Gets ALL valid product IDs (defaults + user-added).
//   - Picks random products and quantities.
//   - Calls inventory.processOrder() which is thread-safe internally.
//   - Sleeps randomly between orders for visible interleaving.
//
// processAllOrders():
//   - Forks N threads, joins all, prints summary.
//   - Summary uses std::count_if and std::accumulate.
//
// No synchronization code here -- all locking is inside Inventory.
// --------------------------------------------------------------------------

#include "OrderProcessor.h"

#include <iostream>
#include <iomanip>
#include <chrono>
#include <random>
#include <sstream>
#include <algorithm>
#include <numeric>

using namespace ThreadConfig;
using namespace OrderLayout;

// -- Constructor --
OrderProcessor::OrderProcessor(Inventory& inv, int threads, int perThread)
    : inventory(inv), numThreads(threads), ordersPerThread(perThread)
{
}

// -- Destructor --
OrderProcessor::~OrderProcessor()
{
}

// --------------------------------------------------------------------------
// workerThread -- runs on each spawned thread
// --------------------------------------------------------------------------
void OrderProcessor::workerThread(Inventory& inv,
                                  int threadNum,
                                  int numOrders)
{
    // -- Thread-local RNG with unique seed per thread --
    std::mt19937 rng(static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count()
        + threadNum * SEED_OFFSET));

    // -- Get snapshot of ALL valid product IDs --
    std::vector<int> productIds = inv.getProductIds();
    if (productIds.empty()) {
        std::cout << "  [Thread-" << threadNum
                  << "] No products available. Exiting.\n";
        return;
    }

    std::uniform_int_distribution<int> productDist(
        0, static_cast<int>(productIds.size()) - 1);
    std::uniform_int_distribution<int> qtyDist(MIN_QTY, MAX_QTY);
    std::uniform_int_distribution<int> sleepDist(MIN_SLEEP_MS, MAX_SLEEP_MS);

    for (int i = 0; i < numOrders; ++i) {
        int selectedId  = productIds[productDist(rng)];
        int selectedQty = qtyDist(rng);

        // -- processOrder() is thread-safe internally --
        inv.processOrder(selectedId, selectedQty, threadNum);

        // -- Random sleep causes visible thread interleaving --
        std::this_thread::sleep_for(
            std::chrono::milliseconds(sleepDist(rng)));
    }
}

// --------------------------------------------------------------------------
// processAllOrders -- fork-join orchestration
// --------------------------------------------------------------------------
void OrderProcessor::processAllOrders()
{
    int totalOrders = numThreads * ordersPerThread;

    const int boxWidth = SUMMARY_WIDTH;

    std::cout << "\n  +" << std::string(boxWidth, '-') << "+\n";
    std::cout << "  | CONCURRENT ORDER PROCESSING"
              << std::string(boxWidth - 30, ' ') << " |\n";
    std::cout << "  +" << std::string(boxWidth, '-') << "+\n";

    std::ostringstream t1, t2, t3;
    t1 << numThreads;
    t2 << ordersPerThread;
    t3 << totalOrders;

    std::cout << "  | Threads           : " << std::left
              << std::setw(boxWidth - 24) << t1.str() << " |\n";
    std::cout << "  | Orders per thread : " << std::left
              << std::setw(boxWidth - 24) << t2.str() << " |\n";
    std::cout << "  | Total orders      : " << std::left
              << std::setw(boxWidth - 24) << t3.str() << " |\n";
    std::cout << "  +" << std::string(boxWidth, '-') << "+\n\n";

    // -- FORK: Launch threads --
    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    auto startTime = std::chrono::high_resolution_clock::now();

    for (int i = 1; i <= numThreads; ++i) {
        threads.emplace_back(workerThread,
                             std::ref(inventory), i, ordersPerThread);
    }

    // -- JOIN: Wait for all threads to complete --
    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                       endTime - startTime).count();

    // -- Summary using STL algorithms --
    std::vector<Order> orders = inventory.getProcessedOrders();

    // -- STL Algorithm: std::count_if --
    int successCount = static_cast<int>(std::count_if(
        orders.begin(), orders.end(),
        [](const Order& o) {
            return o.getStatus() == OrderStatus::SUCCESS;
        }));

    int failCount = static_cast<int>(orders.size()) - successCount;

    // -- STL Algorithm: std::accumulate --
    double totalRevenue = std::accumulate(
        orders.begin(), orders.end(), 0.0,
        [](double sum, const Order& o) {
            return sum + o.getTotalPrice();
        });

    std::ostringstream timeStr, ordStr, sucStr, failStr, revStr;
    timeStr << elapsed << " ms";
    ordStr  << orders.size();
    sucStr  << successCount;
    failStr << failCount;
    revStr  << "R" << std::fixed << std::setprecision(DECIMALS) << totalRevenue;

    std::cout << "\n  +" << std::string(boxWidth, '-') << "+\n";
    std::cout << "  | PROCESSING COMPLETE"
              << std::string(boxWidth - 21, ' ') << " |\n";
    std::cout << "  +" << std::string(boxWidth, '-') << "+\n";
    std::cout << "  | Time elapsed  : " << std::left
              << std::setw(boxWidth - 20) << timeStr.str() << " |\n";
    std::cout << "  | Orders placed : " << std::left
              << std::setw(boxWidth - 20) << ordStr.str() << " |\n";
    std::cout << "  | Successful    : " << std::left
              << std::setw(boxWidth - 20) << sucStr.str() << " |\n";
    std::cout << "  | Failed        : " << std::left
              << std::setw(boxWidth - 20) << failStr.str() << " |\n";
    std::cout << "  | Total revenue : " << std::left
              << std::setw(boxWidth - 20) << revStr.str() << " |\n";
    std::cout << "  +" << std::string(boxWidth, '-') << "+\n";
}
