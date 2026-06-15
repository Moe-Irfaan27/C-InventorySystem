// --------------------------------------------------------------------------
// DiscountedProduct.cpp
// --------------------------------------------------------------------------
// Implements pricing logic: finalPrice = price * (1 - discount / 100)
// 'price' is accessed directly as a protected inherited member.
// --------------------------------------------------------------------------

#include "DiscountedProduct.h"

using namespace DiscountLimits;

// -- Constructor: calls base class constructor, initializes discountPercent --
DiscountedProduct::DiscountedProduct(int id, const std::string& prodName,
                                     double prodPrice, int qty,
                                     double discount)
    : Product(id, prodName, prodPrice, qty),
      discountPercent(discount)
{
}

// -- Destructor: runs before ~Product() automatically --
DiscountedProduct::~DiscountedProduct()
{
}

double DiscountedProduct::getDiscountPercent() const
{
    return discountPercent;
}

double DiscountedProduct::calculateFinalPrice() const
{
    return price * (1.0 - discountPercent / PERCENT_DIVISOR);
}

std::string DiscountedProduct::getType() const
{
    return "Discounted";
}
