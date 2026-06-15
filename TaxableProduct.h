// --------------------------------------------------------------------------
// TaxableProduct.h
// --------------------------------------------------------------------------
// Derived from Product. Represents products with an applied tax.
// Overrides calculateFinalPrice(): price * (1 + taxRate)
// Example: price = R1000, taxRate = 0.15 -> final = R1150.00
// --------------------------------------------------------------------------

#ifndef TAXABLEPRODUCT_H
#define TAXABLEPRODUCT_H

#include "Product.h"

namespace TaxLimits {
    const double MIN_TAX_RATE = 0.0;
    const double MAX_TAX_RATE = 1.0;
}

class TaxableProduct : public Product {
private:
    double taxRate;

public:
    TaxableProduct(int id, const std::string& prodName,
                   double prodPrice, int qty, double rate);
    ~TaxableProduct() override;

    double getTaxRate() const;

    // -- Polymorphic overrides --
    double      calculateFinalPrice() const override;
    std::string getType()             const override;
};

#endif
