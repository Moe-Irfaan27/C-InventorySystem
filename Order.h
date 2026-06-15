// --------------------------------------------------------------------------
// Order.h
// --------------------------------------------------------------------------
// Represents a single customer order transaction.
//
// Thread-Safe ID Generation:
//   Uses std::atomic<int> for the static order ID counter.
//   Atomic post-increment is lock-free and guarantees unique IDs
//   across all threads without needing a mutex.
//
// Design Note:
//   Order does NOT use inheritance because all orders share the
//   same structure. Orders are stored BY VALUE in std::vector.
// --------------------------------------------------------------------------

#ifndef ORDER_H
#define ORDER_H

#include <string>
#include <iostream>
#include <iomanip>
#include <atomic>

// -- Named constants --
namespace OrderLayout {
    const int START_ID       = 1001;
    const int COL_ORDER_ID   = 10;
    const int COL_PROD_ID    = 12;
    const int COL_QTY        = 6;
    const int COL_STATUS     = 10;
    const int COL_TOTAL      = 14;
    const int COL_THREAD     = 14;
    const int TABLE_WIDTH    = 74;
    const int DECIMALS       = 2;
}

// -- Type-safe order status --
enum class OrderStatus {
    PENDING,
    SUCCESS,
    FAILED
};

class Order {
private:
    int         orderId;
    int         productId;
    int         quantityRequested;
    OrderStatus status;
    std::string threadInfo;
    double      totalPrice;
    std::string failureReason;

    // -- Atomic counter: lock-free thread-safe unique ID generation --
    static std::atomic<int> nextOrderId;

public:
    Order(int prodId, int qty);

    // -- Getters --
    int         getOrderId()           const;
    int         getProductId()         const;
    int         getQuantityRequested() const;
    OrderStatus getStatus()            const;
    std::string getStatusString()      const;
    std::string getThreadInfo()        const;
    double      getTotalPrice()        const;
    std::string getFailureReason()     const;

    // -- Setters --
    void setStatus(OrderStatus s);
    void setThreadInfo(const std::string& info);
    void setTotalPrice(double p);
    void setFailureReason(const std::string& reason);

    // -- Display --
    void display() const;

    // -- Static table helpers --
    static void printTableHeader();
    static void printTableFooter();
};

#endif
