// --------------------------------------------------------------------------
// TaxableProduct.cpp
// --------------------------------------------------------------------------
// Implements pricing logic: finalPrice = price * (1 + taxRate)
// 'price' is accessed directly as a protected inherited member.
// --------------------------------------------------------------------------

#include "TaxableProduct.h"

// -- Constructor: calls base class constructor, then initializes taxRate --
TaxableProduct::TaxableProduct(int id, const std::string& prodName,
                               double prodPrice, int qty, double rate)
    : Product(id, prodName, prodPrice, qty),
      taxRate(rate)
{
}

// -- Destructor: runs before ~Product() automatically --
TaxableProduct::~TaxableProduct()
{
}

double TaxableProduct::getTaxRate() const
{
    return taxRate;
}

double TaxableProduct::calculateFinalPrice() const
{
    return price * (1.0 + taxRate);
}

std::string TaxableProduct::getType() const
{
    return "Taxable";
}
