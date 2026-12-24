#include "Workshop.h"
#include <fstream>
#include <iomanip>
#include <system_error>
#include <utility>

bool Workshop::save(const std::filesystem::path& path, std::string& error) const
{
    error.clear();
    auto temporary = path;
    temporary += ".tmp";
    std::ofstream out(temporary);
    if (!out)
    {
        error = "Cannot open temporary save file.";
        return false;
    }

    out << "WORKSHOP 1\n";
    out << day << ' ' << hoursLeft << ' ' << cash << '\n';

    for (const Item& item : inventory.getItems())
        out << std::quoted(item.name) << ' ' << item.quantity << '\n';

    for (const Order& order : orders)
        out << order.id << ' ' << static_cast<int>(order.status) << '\n';

    out << "END\n";
    out.close();
    if (!out)
    {
        error = "Writing the save file failed.";
        return false;
    }

    // Replace the old save only after the new file has been written.
    std::error_code ec;
    std::filesystem::rename(temporary, path, ec);
    if (ec)
    {
        error = "Could not replace save: " + ec.message();
        return false;
    }
    return true;
}

bool Workshop::load(const std::filesystem::path& path, std::string& error)
{
    error.clear();
    std::ifstream in(path);
    if (!in)
    {
        error = "No readable save file.";
        return false;
    }

    // Read into a separate game. A damaged save cannot change the current one.
    Workshop loaded;
    std::string tag;
    int version = 0;
    if (!(in >> tag >> version) || tag != "WORKSHOP" || version != 1)
    {
        error = "Unknown save format or version.";
        return false;
    }

    if (!(in >> loaded.day >> loaded.hoursLeft >> loaded.cash) ||
        loaded.day < 1 || loaded.day > totalDays + 1 ||
        loaded.hoursLeft < 0 || loaded.hoursLeft > shiftHours ||
        loaded.cash < 0 || (loaded.day > totalDays && loaded.hoursLeft != 0))
    {
        error = "Invalid workshop data.";
        return false;
    }

    // The catalogue and recipes are fixed. Only stock counts are restored.
    Inventory restored;
    for (const Item& part : loaded.inventory.getItems())
    {
        std::string name;
        int quantity = 0;
        if (!(in >> std::quoted(name) >> quantity) || name != part.name ||
            !restored.addItem({name, part.price, quantity}))
        {
            error = "Invalid inventory data.";
            return false;
        }
    }

    for (Order& order : loaded.orders)
    {
        int id = 0;
        int status = 0;
        if (!(in >> id >> status) || id != order.id || status < 0 || status > 2)
        {
            error = "Invalid order data.";
            return false;
        }
        order.status = static_cast<OrderStatus>(status);

        if ((order.status == OrderStatus::Pending && order.deadlineDay < loaded.day) ||
            (order.status == OrderStatus::Expired && order.deadlineDay >= loaded.day) ||
            (order.status == OrderStatus::Completed && order.arrivalDay > loaded.day))
        {
            error = "Order status conflicts with the saved day.";
            return false;
        }
    }

    // A balance above all possible revenue is not a valid game state.
    int maximumCash = startingCash;
    for (const Order& order : loaded.orders)
        if (order.status == OrderStatus::Completed)
            maximumCash += order.payment;

    std::string extra;
    if (loaded.cash > maximumCash || !(in >> tag) || tag != "END" || (in >> extra))
    {
        error = "Invalid save balance or unexpected data.";
        return false;
    }

    loaded.inventory = std::move(restored);
    *this = std::move(loaded);
    return true;
}
