// --------------------------------------------------------------------------
// Product.h
// --------------------------------------------------------------------------
// Abstract base class for all product types.
//
// OOP Concepts:
//   - Abstraction:   Pure virtual functions prevent direct instantiation.
//   - Encapsulation: Protected data members with public interface.
//   - Inheritance:   TaxableProduct and DiscountedProduct extend this.
//   - Polymorphism:  Virtual functions enable runtime dispatch.
//
// Memory Management:
//   Products are stored as std::shared_ptr<Product> because:
//     1. The inventory map holds the primary owning reference.
//     2. Search methods return shared_ptr copies for safe access.
//     3. Worker threads hold temporary references during processing.
//     4. Sort operations copy shared_ptrs into temporary vectors.
//   All allocation uses std::make_shared -- zero raw new/delete.
// --------------------------------------------------------------------------

#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>
#include <iostream>
#include <iomanip>

// -- Named constants replacing all magic numbers --
namespace ProductLayout {
    const int COL_ID         = 8;
    const int COL_NAME       = 26;
    const int COL_BASE       = 14;
    const int COL_STOCK      = 8;
    const int COL_FINAL      = 14;
    const int COL_TYPE       = 12;
    const int DECIMALS       = 2;
    const int TABLE_WIDTH    = 82;
}

class Product {
protected:
    int         productId;
    std::string name;
    double      price;
    int         quantity;

public:
    Product(int id, const std::string& prodName,
            double prodPrice, int qty);

    // -- Virtual destructor ensures proper derived class cleanup --
    // -- when destroying through a base class shared_ptr         --
    virtual ~Product();

    // -- Getters --
    int         getId()       const;
    std::string getName()     const;
    double      getPrice()    const;
    int         getQuantity() const;

    // -- Setter --
    void setQuantity(int qty);

    // -- Stock guard: returns false if insufficient, never goes negative --
    bool reduceStock(int amount);

    // -- Pure virtual: derived classes define their own pricing --
    virtual double      calculateFinalPrice() const = 0;
    virtual std::string getType()             const = 0;

    // -- Display one row in the product table --
    virtual void display() const;

    // -- Static helpers for consistent table formatting --
    static void printTableHeader();
    static void printTableDivider();
    static void printTableFooter();
};

#endif
