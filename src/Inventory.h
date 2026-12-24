#pragma once

#include "Item.h"
#include <vector>

class Inventory
{
public:
    static constexpr int maxQuantity = 99;

    bool addItem(const Item& item);
    bool removeItem(const std::string& name, int quantity);
    const Item* findItem(const std::string& name) const;
    const std::vector<Item>& getItems() const;

private:
    std::vector<Item> items;
};
