#pragma once

#include <string>
#include <vector>

enum class OrderStatus
{
    Pending,
    Completed,
    Expired
};

struct PartRequirement
{
    std::string name;
    int quantity;
};

struct Order
{
    int id;
    std::string device;
    std::string fault;
    int arrivalDay;
    int deadlineDay;
    int hours;
    int payment;
    std::vector<PartRequirement> parts;
    OrderStatus status = OrderStatus::Pending;
};
