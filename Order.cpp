// --------------------------------------------------------------------------
// Order.cpp
// --------------------------------------------------------------------------
// Implementation of the Order class.
// The static atomic counter guarantees unique IDs across all threads.
// --------------------------------------------------------------------------

#include "Order.h"

using namespace OrderLayout;

// -- Initialize static atomic counter --
std::atomic<int> Order::nextOrderId(START_ID);

// -- Constructor: auto-assigns unique ID via atomic increment --
Order::Order(int prodId, int qty)
    : orderId(nextOrderId++),
      productId(prodId),
      quantityRequested(qty),
      status(OrderStatus::PENDING),
      threadInfo(""),
      totalPrice(0.0),
      failureReason("")
{
}

// -- Getters --
int         Order::getOrderId()           const { return orderId; }
int         Order::getProductId()         const { return productId; }
int         Order::getQuantityRequested() const { return quantityRequested; }
OrderStatus Order::getStatus()            const { return status; }
std::string Order::getThreadInfo()        const { return threadInfo; }
double      Order::getTotalPrice()        const { return totalPrice; }
std::string Order::getFailureReason()     const { return failureReason; }

std::string Order::getStatusString() const
{
    switch (status) {
        case OrderStatus::SUCCESS: return "SUCCESS";
        case OrderStatus::FAILED:  return "FAILED";
        default:                   return "PENDING";
    }
}

// -- Setters --
void Order::setStatus(OrderStatus s)               { status = s; }
void Order::setThreadInfo(const std::string& info)  { threadInfo = info; }
void Order::setTotalPrice(double p)                 { totalPrice = p; }
void Order::setFailureReason(const std::string& reason) { failureReason = reason; }

// -- Display one order as a formatted table row --
void Order::display() const
{
    std::cout << "  | "
              << std::left  << std::setw(COL_ORDER_ID) << orderId
              << "| "
              << std::left  << std::setw(COL_PROD_ID)  << productId
              << "| "
              << std::right << std::setw(COL_QTY)      << quantityRequested
              << " | "
              << std::left  << std::setw(COL_STATUS)   << getStatusString()
              << "| R"
              << std::right << std::setw(COL_TOTAL - 1)
              << std::fixed << std::setprecision(DECIMALS) << totalPrice
              << " | "
              << std::left  << std::setw(COL_THREAD)   << threadInfo
              << "|" << "\n";
}

// -- Static table helpers --
void Order::printTableHeader()
{
    std::cout << "\n  +"
              << std::string(COL_ORDER_ID + 1, '-') << "+"
              << std::string(COL_PROD_ID + 1, '-') << "+"
              << std::string(COL_QTY + 2, '-') << "+"
              << std::string(COL_STATUS + 1, '-') << "+"
              << std::string(COL_TOTAL + 2, '-') << "+"
              << std::string(COL_THREAD + 1, '-') << "+\n";

    std::cout << "  | "
              << std::left  << std::setw(COL_ORDER_ID) << "OrderID"
              << "| "
              << std::left  << std::setw(COL_PROD_ID)  << "ProductID"
              << "| "
              << std::right << std::setw(COL_QTY)      << "Qty"
              << " | "
              << std::left  << std::setw(COL_STATUS)   << "Status"
              << "| "
              << std::right << std::setw(COL_TOTAL)    << "Total(R)"
              << " | "
              << std::left  << std::setw(COL_THREAD)   << "Thread"
              << "|" << "\n";

    std::cout << "  +"
              << std::string(COL_ORDER_ID + 1, '-') << "+"
              << std::string(COL_PROD_ID + 1, '-') << "+"
              << std::string(COL_QTY + 2, '-') << "+"
              << std::string(COL_STATUS + 1, '-') << "+"
              << std::string(COL_TOTAL + 2, '-') << "+"
              << std::string(COL_THREAD + 1, '-') << "+\n";
}

void Order::printTableFooter()
{
    std::cout << "  +"
              << std::string(COL_ORDER_ID + 1, '-') << "+"
              << std::string(COL_PROD_ID + 1, '-') << "+"
              << std::string(COL_QTY + 2, '-') << "+"
              << std::string(COL_STATUS + 1, '-') << "+"
              << std::string(COL_TOTAL + 2, '-') << "+"
              << std::string(COL_THREAD + 1, '-') << "+\n";
}
