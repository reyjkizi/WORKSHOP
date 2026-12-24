#pragma once

#include "Inventory.h"
#include "Order.h"
#include <filesystem>

enum class Result
{
    Success,
    Finished,
    UnknownPart,
    InvalidQuantity,
    StockLimit,
    InsufficientFunds,
    UnknownOrder,
    NotArrived,
    OrderClosed,
    InsufficientTime,
    MissingParts
};

class Workshop
{
public:
    static constexpr int totalDays = 5;
    static constexpr int shiftHours = 5;
    static constexpr int startingCash = 900;
    static constexpr int targetCash = 2500;
    static constexpr int targetRepairs = 6;

    Workshop();

    Result buyPart(const std::string& name, int quantity);
    Result repairOrder(int id);
    Result endDay();

    bool save(const std::filesystem::path& path, std::string& error) const;
    bool load(const std::filesystem::path& path, std::string& error);

    int getCash() const;
    int getDay() const;
    int getHoursLeft() const;
    int completedCount() const;
    int expiredCount() const;
    bool isFinished() const;
    bool isSuccessful() const;
    const Inventory& getInventory() const;
    const std::vector<Order>& getOrders() const;

private:
    Inventory inventory;
    std::vector<Order> orders;
    int cash = startingCash;
    int day = 1;
    int hoursLeft = shiftHours;
};
