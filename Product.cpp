// --------------------------------------------------------------------------
// Product.cpp
// --------------------------------------------------------------------------
// Implementation of the Product abstract base class.
// Pure virtual methods have no implementation here.
// --------------------------------------------------------------------------

#include "Product.h"

using namespace ProductLayout;

// -- Constructor --
Product::Product(int id, const std::string& prodName,
                 double prodPrice, int qty)
    : productId(id), name(prodName), price(prodPrice), quantity(qty)
{
}

// -- Virtual destructor --
Product::~Product()
{
}

// -- Getters --
int         Product::getId()       const { return productId; }
std::string Product::getName()     const { return name; }
double      Product::getPrice()    const { return price; }
int         Product::getQuantity() const { return quantity; }

// -- Setter --
void Product::setQuantity(int qty) { quantity = qty; }

// --------------------------------------------------------------------------
// reduceStock
// --------------------------------------------------------------------------
bool Product::reduceStock(int amount)
{
    if (quantity >= amount && amount > 0) {
        quantity -= amount;
        return true;
    }
    return false;
}

// --------------------------------------------------------------------------
// display -- prints one product as a formatted table row
// --------------------------------------------------------------------------
void Product::display() const
{
    std::cout << "  | "
              << std::left  << std::setw(COL_ID)   << productId
              << "| "
              << std::left  << std::setw(COL_NAME) << name
              << "| R"
              << std::right << std::setw(COL_BASE - 1)
              << std::fixed << std::setprecision(DECIMALS) << price
              << " | "
              << std::right << std::setw(COL_STOCK) << quantity
              << " | R"
              << std::right << std::setw(COL_FINAL - 1)
              << std::fixed << std::setprecision(DECIMALS)
              << calculateFinalPrice()
              << " | "
              << std::left  << std::setw(COL_TYPE) << getType()
              << "|" << "\n";
}

// --------------------------------------------------------------------------
// Static table formatting helpers
// --------------------------------------------------------------------------
void Product::printTableHeader()
{
    std::cout << "\n  +"
              << std::string(COL_ID + 1, '-') << "+"
              << std::string(COL_NAME + 1, '-') << "+"
              << std::string(COL_BASE + 2, '-') << "+"
              << std::string(COL_STOCK + 2, '-') << "+"
              << std::string(COL_FINAL + 2, '-') << "+"
              << std::string(COL_TYPE + 1, '-') << "+\n";

    std::cout << "  | "
              << std::left  << std::setw(COL_ID)   << "ID"
              << "| "
              << std::left  << std::setw(COL_NAME) << "Product Name"
              << "| "
              << std::right << std::setw(COL_BASE) << "Base Price(R)"
              << " | "
              << std::right << std::setw(COL_STOCK) << "Stock"
              << " | "
              << std::right << std::setw(COL_FINAL) << "Final Price(R)"
              << " | "
              << std::left  << std::setw(COL_TYPE) << "Type"
              << "|" << "\n";

    std::cout << "  +"
              << std::string(COL_ID + 1, '-') << "+"
              << std::string(COL_NAME + 1, '-') << "+"
              << std::string(COL_BASE + 2, '-') << "+"
              << std::string(COL_STOCK + 2, '-') << "+"
              << std::string(COL_FINAL + 2, '-') << "+"
              << std::string(COL_TYPE + 1, '-') << "+\n";
}

void Product::printTableDivider()
{
    std::cout << "  +"
              << std::string(COL_ID + 1, '-') << "+"
              << std::string(COL_NAME + 1, '-') << "+"
              << std::string(COL_BASE + 2, '-') << "+"
              << std::string(COL_STOCK + 2, '-') << "+"
              << std::string(COL_FINAL + 2, '-') << "+"
              << std::string(COL_TYPE + 1, '-') << "+\n";
}

void Product::printTableFooter()
{
    std::cout << "  +"
              << std::string(COL_ID + 1, '-') << "+"
              << std::string(COL_NAME + 1, '-') << "+"
              << std::string(COL_BASE + 2, '-') << "+"
              << std::string(COL_STOCK + 2, '-') << "+"
              << std::string(COL_FINAL + 2, '-') << "+"
              << std::string(COL_TYPE + 1, '-') << "+\n";
}
