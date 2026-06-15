// --------------------------------------------------------------------------
// Inventory.cpp
// --------------------------------------------------------------------------
// Thread-safe implementation of the Inventory class.
//
// STL Algorithms used:
//   std::find_if, std::sort, std::for_each, std::transform
//
// Synchronization:
//   Every method that touches 'products' locks inventoryMutex.
//   Every method that touches 'processedOrders' locks ordersMutex.
//   lock_guard (RAII) guarantees unlock even on exceptions.
// --------------------------------------------------------------------------

#include "Inventory.h"
#include "TaxableProduct.h"
#include "DiscountedProduct.h"

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <sstream>
#include <fstream>
#include <cctype>

using namespace ProductLayout;

// --------------------------------------------------------------------------
// Constructor / Destructor
// --------------------------------------------------------------------------
Inventory::Inventory()  {}
Inventory::~Inventory() {}

// --------------------------------------------------------------------------
// addProduct
// --------------------------------------------------------------------------
bool Inventory::addProduct(std::shared_ptr<Product> product)
{
    // -- Acquire inventoryMutex. Released automatically on scope exit. --
    std::lock_guard<std::mutex> lock(inventoryMutex);

    int id = product->getId();

    // -- Check for duplicate using map::find -- O(log n) --
    if (products.find(id) != products.end()) {
        std::cout << "\n  [ERROR] Product ID " << id
                  << " already exists. Cannot add duplicate.\n";
        return false;
    }

    // -- Insert shared_ptr into map. Reference count increments. --
    products[id] = product;

    // -- Confirmation output showing what was added --
    std::cout << "\n  [OK] Product added successfully!";
    Product::printTableHeader();
    product->display();
    Product::printTableFooter();
    std::cout << "  Total products now in inventory: "
              << products.size() << "\n";

    return true;
}

// --------------------------------------------------------------------------
// removeProduct
// --------------------------------------------------------------------------
bool Inventory::removeProduct(int productId)
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    auto it = products.find(productId);
    if (it != products.end()) {
        std::string removedName = it->second->getName();
        products.erase(it);

        std::cout << "\n  [OK] Removed: " << removedName
                  << " (ID " << productId << ")\n";
        std::cout << "  Remaining products: " << products.size() << "\n";
        return true;
    }

    std::cout << "\n  [ERROR] Product ID " << productId
              << " not found in inventory.\n";
    return false;
}

// --------------------------------------------------------------------------
// displayAllProducts
// --------------------------------------------------------------------------
void Inventory::displayAllProducts() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    if (products.empty()) {
        std::cout << "\n  [INFO] Inventory is empty. Add products first.\n";
        return;
    }

    Product::printTableHeader();

    // -- STL Algorithm: std::for_each --
    std::for_each(products.begin(), products.end(),
        [](const std::pair<const int,
                           std::shared_ptr<Product>>& entry) {
            entry.second->display();
        });

    Product::printTableFooter();
    std::cout << "  Total products in inventory: "
              << products.size() << "\n";
}

// --------------------------------------------------------------------------
// searchById -- uses std::map::find -- O(log n)
// --------------------------------------------------------------------------
std::shared_ptr<Product> Inventory::searchById(int productId) const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    auto it = products.find(productId);
    if (it != products.end()) {
        return it->second;
    }
    return nullptr;
}

// --------------------------------------------------------------------------
// searchByName -- uses std::find_if + std::transform
// --------------------------------------------------------------------------
std::shared_ptr<Product> Inventory::searchByName(
    const std::string& searchTerm) const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    // -- Convert search term to lowercase using std::transform --
    std::string searchLower = searchTerm;
    std::transform(searchLower.begin(), searchLower.end(),
                   searchLower.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    // -- STL Algorithm: std::find_if with predicate lambda --
    auto it = std::find_if(products.begin(), products.end(),
        [&searchLower](const std::pair<const int,
                       std::shared_ptr<Product>>& entry) {
            std::string prodName = entry.second->getName();
            std::transform(prodName.begin(), prodName.end(),
                           prodName.begin(),
                           [](unsigned char c) {
                               return std::tolower(c);
                           });
            return prodName.find(searchLower) != std::string::npos;
        });

    if (it != products.end()) {
        return it->second;
    }
    return nullptr;
}

// --------------------------------------------------------------------------
// sortByPrice
// --------------------------------------------------------------------------
void Inventory::sortByPrice() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    if (products.empty()) {
        std::cout << "\n  [INFO] Inventory is empty.\n";
        return;
    }

    std::vector<std::shared_ptr<Product>> sortedVec;
    sortedVec.reserve(products.size());
    for (const auto& entry : products) {
        sortedVec.push_back(entry.second);
    }

    // -- STL Algorithm: std::sort with custom lambda comparator --
    std::sort(sortedVec.begin(), sortedVec.end(),
        [](const std::shared_ptr<Product>& a,
           const std::shared_ptr<Product>& b) {
            return a->calculateFinalPrice() < b->calculateFinalPrice();
        });

    std::cout << "\n  >> Sorted by Final Price (ascending)";
    Product::printTableHeader();
    std::for_each(sortedVec.begin(), sortedVec.end(),
        [](const std::shared_ptr<Product>& p) { p->display(); });
    Product::printTableFooter();
    std::cout << "  Total products: " << sortedVec.size() << "\n";
}

// --------------------------------------------------------------------------
// sortByQuantity
// --------------------------------------------------------------------------
void Inventory::sortByQuantity() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    if (products.empty()) {
        std::cout << "\n  [INFO] Inventory is empty.\n";
        return;
    }

    std::vector<std::shared_ptr<Product>> sortedVec;
    sortedVec.reserve(products.size());
    for (const auto& entry : products) {
        sortedVec.push_back(entry.second);
    }

    std::sort(sortedVec.begin(), sortedVec.end(),
        [](const std::shared_ptr<Product>& a,
           const std::shared_ptr<Product>& b) {
            return a->getQuantity() < b->getQuantity();
        });

    std::cout << "\n  >> Sorted by Stock Quantity (ascending)";
    Product::printTableHeader();
    std::for_each(sortedVec.begin(), sortedVec.end(),
        [](const std::shared_ptr<Product>& p) { p->display(); });
    Product::printTableFooter();
    std::cout << "  Total products: " << sortedVec.size() << "\n";
}

// --------------------------------------------------------------------------
// processOrder -- THREAD-SAFE CRITICAL SECTION
// --------------------------------------------------------------------------
Order Inventory::processOrder(int productId, int quantity, int threadNum)
{
    // -- Step 1: Create order with atomic unique ID --
    Order order(productId, quantity);

    std::ostringstream threadLabel;
    threadLabel << "Thread-" << threadNum;
    order.setThreadInfo(threadLabel.str());

    {
        // -- CRITICAL SECTION 1: Inventory Access --
        std::lock_guard<std::mutex> lock(inventoryMutex);

        auto it = products.find(productId);

        if (it == products.end()) {
            order.setStatus(OrderStatus::FAILED);
            order.setTotalPrice(0.0);
            order.setFailureReason("Product ID not found");
            std::cout << "  [" << order.getThreadInfo()
                      << "] Order #" << order.getOrderId()
                      << "  FAILED   | Product ID " << productId
                      << " not found\n";
        }
        else {
            std::shared_ptr<Product>& product = it->second;

            if (product->reduceStock(quantity)) {
                // -- Polymorphic call: correct derived price used --
                double total = product->calculateFinalPrice() * quantity;
                order.setStatus(OrderStatus::SUCCESS);
                order.setTotalPrice(total);
                order.setFailureReason("");

                std::cout << "  [" << order.getThreadInfo()
                          << "] Order #" << order.getOrderId()
                          << "  SUCCESS | " << product->getName()
                          << " x" << quantity
                          << " | Total: R" << std::fixed
                          << std::setprecision(DECIMALS) << total
                          << " | Stock: "
                          << product->getQuantity() << "\n";
            }
            else {
                order.setStatus(OrderStatus::FAILED);
                order.setTotalPrice(0.0);
                order.setFailureReason("Insufficient stock");

                std::cout << "  [" << order.getThreadInfo()
                          << "] Order #" << order.getOrderId()
                          << "  FAILED  | " << product->getName()
                          << " | Need: " << quantity
                          << " | Have: "
                          << product->getQuantity() << "\n";
            }
        }
        // -- lock_guard destructor RELEASES inventoryMutex here --
    }

    {
        // -- CRITICAL SECTION 2: Order Storage --
        std::lock_guard<std::mutex> lock(ordersMutex);
        processedOrders.push_back(order);
        // -- lock_guard destructor RELEASES ordersMutex here --
    }

    return order;
}

// --------------------------------------------------------------------------
// Accessors -- each locks its respective mutex
// --------------------------------------------------------------------------
std::vector<Order> Inventory::getProcessedOrders() const
{
    std::lock_guard<std::mutex> lock(ordersMutex);
    return processedOrders;
}

std::vector<int> Inventory::getProductIds() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::vector<int> ids;
    ids.reserve(products.size());
    for (const auto& entry : products) {
        ids.push_back(entry.first);
    }
    return ids;
}

int Inventory::getProductCount() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    return static_cast<int>(products.size());
}


std::vector<std::shared_ptr<Product>> Inventory::getAllProductsSnapshot() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::vector<std::shared_ptr<Product>> snapshot;
    snapshot.reserve(products.size());
    for (const auto& entry : products) {
        snapshot.push_back(entry.second);
    }
    return snapshot;
}

std::vector<std::shared_ptr<Product>> Inventory::getProductsSortedByPriceSnapshot() const
{
    std::vector<std::shared_ptr<Product>> snapshot = getAllProductsSnapshot();
    std::sort(snapshot.begin(), snapshot.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a->calculateFinalPrice() < b->calculateFinalPrice();
        });
    return snapshot;
}

std::vector<std::shared_ptr<Product>> Inventory::getProductsSortedByQuantitySnapshot() const
{
    std::vector<std::shared_ptr<Product>> snapshot = getAllProductsSnapshot();
    std::sort(snapshot.begin(), snapshot.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a->getQuantity() < b->getQuantity();
        });
    return snapshot;
}

// --------------------------------------------------------------------------
// loadDefaultProducts -- 16 pre-loaded products (8 Taxable + 8 Discounted)
// --------------------------------------------------------------------------
void Inventory::loadDefaultProducts()
{
    std::cout << "\n  Loading default inventory...\n\n";

    // -- 8 Taxable Products --
    addProduct(std::make_shared<TaxableProduct>(
        101, "Laptop Pro 15",      14999.99, 50,  0.15));
    addProduct(std::make_shared<TaxableProduct>(
        102, "Smartphone X12",      9999.99, 80,  0.10));
    addProduct(std::make_shared<TaxableProduct>(
        104, "4K UHD Monitor",      5999.99, 60,  0.12));
    addProduct(std::make_shared<TaxableProduct>(
        106, "Gaming Mouse RGB",     799.99, 300, 0.08));
    addProduct(std::make_shared<TaxableProduct>(
        108, "Webcam HD 1080p",     1349.99, 100, 0.10));
    addProduct(std::make_shared<TaxableProduct>(
        110, "External SSD 1TB",    1999.99, 75,  0.15));
    addProduct(std::make_shared<TaxableProduct>(
        112, "Tablet Pro 11",       8499.99, 40,  0.12));
    addProduct(std::make_shared<TaxableProduct>(
        114, "WiFi Router AX",      2699.99, 90,  0.10));

    // -- 8 Discounted Products --
    addProduct(std::make_shared<DiscountedProduct>(
        103, "Bluetooth Headphones", 2249.99, 200, 20.0));
    addProduct(std::make_shared<DiscountedProduct>(
        105, "Mech Keyboard TKL",    1199.99, 150, 15.0));
    addProduct(std::make_shared<DiscountedProduct>(
        107, "USB-C Cable 2m",        199.99, 500, 10.0));
    addProduct(std::make_shared<DiscountedProduct>(
        109, "RGB Mouse Pad XL",      299.99, 400, 25.0));
    addProduct(std::make_shared<DiscountedProduct>(
        111, "Silicone Phone Case",   399.99, 350, 30.0));
    addProduct(std::make_shared<DiscountedProduct>(
        113, "Screen Protector 2pk",  149.99, 600, 5.0));
    addProduct(std::make_shared<DiscountedProduct>(
        115, "HDMI Cable 2m",         249.99, 250, 12.0));
    addProduct(std::make_shared<DiscountedProduct>(
        116, "Power Bank 20000mAh",   899.99, 120, 18.0));
}

// --------------------------------------------------------------------------
// logOrdersToFile -- thread-safe CSV export
// --------------------------------------------------------------------------
void Inventory::logOrdersToFile(const std::string& filename) const
{
    std::lock_guard<std::mutex> lock(ordersMutex);

    if (processedOrders.empty()) {
        std::cout << "  [INFO] No orders to log.\n";
        return;
    }

    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cout << "  [ERROR] Cannot open \"" << filename
                  << "\" for writing.\n";
        return;
    }

    file << "OrderID,ProductID,Quantity,Status,TotalPrice,Thread,FailureReason\n";
    for (const auto& order : processedOrders) {
        file << order.getOrderId()           << ","
             << order.getProductId()         << ","
             << order.getQuantityRequested() << ","
             << order.getStatusString()      << ","
             << std::fixed << std::setprecision(OrderLayout::DECIMALS)
             << order.getTotalPrice()        << ","
             << order.getThreadInfo()        << ","
             << order.getFailureReason()     << "\n";
    }

    file.close();
    std::cout << "  [OK] " << processedOrders.size()
              << " orders logged to \"" << filename << "\"\n";
}
