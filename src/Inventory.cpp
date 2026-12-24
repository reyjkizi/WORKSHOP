#include "Inventory.h"

bool Inventory::addItem(const Item& item)
{
    if (item.name.empty() || item.price <= 0 || item.quantity < 0 ||
        item.quantity > maxQuantity)
        return false;

    for (Item& existing : items)
    {
        if (existing.name == item.name)
        {
            if (existing.price != item.price ||
                item.quantity > maxQuantity - existing.quantity)
                return false;

            existing.quantity += item.quantity;
            return true;
        }
    }

    items.push_back(item);
    return true;
}

bool Inventory::removeItem(const std::string& name, int quantity)
{
    if (quantity <= 0)
        return false;

    for (Item& item : items)
    {
        if (item.name == name && item.quantity >= quantity)
        {
            item.quantity -= quantity;
            return true;
        }
    }
    return false;
}

const Item* Inventory::findItem(const std::string& name) const
{
    for (const Item& item : items)
    {
        if (item.name == name)
            return &item;
    }
    return nullptr;
}

const std::vector<Item>& Inventory::getItems() const
{
    return items;
}
