// --------------------------------------------------------------------------
// DiscountedProduct.h
// --------------------------------------------------------------------------
// Derived from Product. Represents products with a percentage discount.
// Overrides calculateFinalPrice(): price * (1 - discountPercent / 100)
// Example: price = R1000, discount = 20% -> final = R800.00
// --------------------------------------------------------------------------

#ifndef DISCOUNTEDPRODUCT_H
#define DISCOUNTEDPRODUCT_H

#include "Product.h"

namespace DiscountLimits {
    const double MIN_DISCOUNT    = 0.0;
    const double MAX_DISCOUNT    = 100.0;
    const double PERCENT_DIVISOR = 100.0;
}

class DiscountedProduct : public Product {
private:
    double discountPercent;

public:
    DiscountedProduct(int id, const std::string& prodName,
                      double prodPrice, int qty, double discount);
    ~DiscountedProduct() override;

    double getDiscountPercent() const;

    // -- Polymorphic overrides --
    double      calculateFinalPrice() const override;
    std::string getType()             const override;
};

#endif
