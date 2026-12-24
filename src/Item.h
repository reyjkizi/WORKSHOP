#pragma once

#include <string>

struct Item
{
    std::string name;
    int price;       // Whole currency units, not floating-point money.
    int quantity;
};
