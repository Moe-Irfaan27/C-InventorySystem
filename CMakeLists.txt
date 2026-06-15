cmake_minimum_required(VERSION 3.20)
project(InventorySFMLSubmission)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Update this only if your SFML location is different.
set(CMAKE_PREFIX_PATH "C:/Users/Student/Documents/SFML-3.1.0")

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)

add_executable(InventorySFMLSubmission
    main.cpp
    SfmlGuiApp.cpp
    SfmlGuiApp.h
    Product.cpp
    Product.h
    TaxableProduct.cpp
    TaxableProduct.h
    DiscountedProduct.cpp
    DiscountedProduct.h
    Inventory.cpp
    Inventory.h
    Order.cpp
    Order.h
    OrderProcessor.cpp
    OrderProcessor.h
)

target_link_libraries(InventorySFMLSubmission PRIVATE SFML::Graphics SFML::Window SFML::System)
