// --------------------------------------------------------------------------
// Inventory.h
// --------------------------------------------------------------------------
// Thread-safe inventory management class.
//
// Synchronization Strategy:
//   - inventoryMutex protects the products std::map.
//   - ordersMutex protects the processedOrders std::vector.
//   - Two separate mutexes reduce contention (independent data).
//   - Mutexes are NEVER held simultaneously -- no deadlock possible.
//   - std::lock_guard (RAII) ensures automatic unlock on scope exit.
//
// STL Containers:
//   - std::map<int, shared_ptr<Product>> -- O(log n), unique keys, sorted
//   - std::vector<Order> -- O(1) append, cache-friendly, STL compatible
//
// Smart Pointers:
//   - shared_ptr<Product> for polymorphic storage and shared access.
//   - All creation via std::make_shared -- zero raw new/delete.
// --------------------------------------------------------------------------

#ifndef INVENTORY_H
#define INVENTORY_H

#include <map>
#include <vector>
#include <memory>
#include <mutex>
#include <string>

#include "Product.h"
#include "Order.h"

class Inventory {
private:
    // -- Product storage: key = product ID --
    std::map<int, std::shared_ptr<Product>> products;
    mutable std::mutex inventoryMutex;

    // -- Order storage: all processed orders --
    std::vector<Order> processedOrders;
    mutable std::mutex ordersMutex;

public:
    Inventory();
    ~Inventory();

    // -- Product CRUD --
    bool addProduct(std::shared_ptr<Product> product);
    bool removeProduct(int productId);
    void displayAllProducts() const;

    // -- Search --
    std::shared_ptr<Product> searchById(int productId) const;
    std::shared_ptr<Product> searchByName(const std::string& term) const;

    // -- Sort --
    void sortByPrice()    const;
    void sortByQuantity() const;

    // -- Order processing (thread-safe) --
    Order processOrder(int productId, int quantity, int threadNum);

    // -- Accessors --
    std::vector<Order> getProcessedOrders() const;
    std::vector<int>   getProductIds()      const;
    int                getProductCount()    const;
    std::vector<std::shared_ptr<Product>> getAllProductsSnapshot() const;
    std::vector<std::shared_ptr<Product>> getProductsSortedByPriceSnapshot() const;
    std::vector<std::shared_ptr<Product>> getProductsSortedByQuantitySnapshot() const;

    // -- Initialization --
    void loadDefaultProducts();

    // -- File logging --
    void logOrdersToFile(const std::string& filename) const;
};

#endif
