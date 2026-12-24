#include "Workshop.h"

Workshop::Workshop()
{
    inventory.addItem({"Fuse", 60, 1});
    inventory.addItem({"Capacitor", 80, 1});
    inventory.addItem({"Connector", 150, 0});
    inventory.addItem({"Battery", 350, 0});
    inventory.addItem({"Cooling fan", 260, 0});
    inventory.addItem({"Thermal paste", 120, 0});

    orders = {
        {1, "Wi-Fi router", "Power board failure", 1, 1, 2, 420,
            {{"Fuse", 1}, {"Capacitor", 2}}},
        {2, "Portable speaker", "Battery and charging port fault", 1, 2, 3, 850,
            {{"Battery", 1}, {"Connector", 1}}},
        {3, "Game console", "Cooling system failure", 1, 2, 2, 580,
            {{"Cooling fan", 1}, {"Thermal paste", 1}}},
        {4, "LCD monitor", "Damaged power supply", 2, 3, 3, 650,
            {{"Capacitor", 3}, {"Fuse", 1}}},
        {5, "Audio mixer", "Broken input sockets", 2, 3, 2, 520,
            {{"Connector", 2}}},
        {6, "Mini PC", "Overheating under load", 3, 4, 3, 860,
            {{"Cooling fan", 1}, {"Thermal paste", 2}}},
        {7, "Radio receiver", "Intermittent signal", 3, 4, 2, 550,
            {{"Connector", 1}, {"Capacitor", 2}}},
        {8, "Backup power supply", "Failed battery pack", 4, 5, 4, 1400,
            {{"Battery", 2}, {"Fuse", 1}}}
    };
}

Result Workshop::buyPart(const std::string& name, int quantity)
{
    if (isFinished())
        return Result::Finished;

    const Item* part = inventory.findItem(name);
    if (part == nullptr)
        return Result::UnknownPart;
    if (quantity <= 0)
        return Result::InvalidQuantity;
    if (quantity > Inventory::maxQuantity - part->quantity)
        return Result::StockLimit;

    // The inventory limit bounds quantity, so the multiplication is safe.
    int cost = part->price * quantity;
    if (cost > cash)
        return Result::InsufficientFunds;

    Item purchase{name, part->price, quantity};
    if (!inventory.addItem(purchase))
        return Result::StockLimit;

    cash -= cost;
    return Result::Success;
}

Result Workshop::repairOrder(int id)
{
    if (isFinished())
        return Result::Finished;

    for (Order& order : orders)
    {
        if (order.id != id)
            continue;
        if (order.arrivalDay > day)
            return Result::NotArrived;
        if (order.status != OrderStatus::Pending)
            return Result::OrderClosed;
        if (order.hours > hoursLeft)
            return Result::InsufficientTime;

        // Check every requirement BEFORE consuming anything.
        for (const PartRequirement& requirement : order.parts)
        {
            const Item* part = inventory.findItem(requirement.name);
            if (part == nullptr || part->quantity < requirement.quantity)
                return Result::MissingParts;
        }

        // Recipes contain each part name only once (see tests).
        for (const PartRequirement& requirement : order.parts)
            inventory.removeItem(requirement.name, requirement.quantity);

        hoursLeft -= order.hours;
        cash += order.payment;
        order.status = OrderStatus::Completed;
        return Result::Success;
    }
    return Result::UnknownOrder;
}

Result Workshop::endDay()
{
    if (isFinished())
        return Result::Finished;

    for (Order& order : orders)
    {
        if (order.status == OrderStatus::Pending && order.deadlineDay == day)
            order.status = OrderStatus::Expired;
    }

    ++day;
    hoursLeft = day <= totalDays ? shiftHours : 0;
    return Result::Success;
}

int Workshop::getCash() const { return cash; }
int Workshop::getDay() const { return day; }
int Workshop::getHoursLeft() const { return hoursLeft; }
const Inventory& Workshop::getInventory() const { return inventory; }
const std::vector<Order>& Workshop::getOrders() const { return orders; }

int Workshop::completedCount() const
{
    int count = 0;
    for (const Order& order : orders)
        if (order.status == OrderStatus::Completed)
            ++count;
    return count;
}

int Workshop::expiredCount() const
{
    int count = 0;
    for (const Order& order : orders)
        if (order.status == OrderStatus::Expired)
            ++count;
    return count;
}

bool Workshop::isFinished() const
{
    return day > totalDays ||
           completedCount() + expiredCount() == static_cast<int>(orders.size());
}

bool Workshop::isSuccessful() const
{
    return isFinished() && completedCount() >= targetRepairs && cash >= targetCash;
}
