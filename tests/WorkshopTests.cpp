#include "Workshop.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

namespace
{
    int checks = 0;

    void check(bool condition, const char* message)
    {
        ++checks;
        if (!condition)
            throw std::runtime_error(message);
    }

    int stock(const Workshop& game, const std::string& name)
    {
        const Item* item = game.getInventory().findItem(name);
        if (item == nullptr)
            throw std::runtime_error("Test part is missing from catalogue");
        return item->quantity;
    }

    void buyRequiredParts(Workshop& game, int id)
    {
        for (const Order& order : game.getOrders())
        {
            if (order.id != id)
                continue;
            for (const PartRequirement& requirement : order.parts)
            {
                int missing = requirement.quantity - stock(game, requirement.name);
                if (missing > 0)
                    check(game.buyPart(requirement.name, missing) == Result::Success,
                          "Buying required parts should succeed");
            }
            return;
        }
        throw std::runtime_error("Unknown order in test");
    }

    void complete(Workshop& game, int id)
    {
        buyRequiredParts(game, id);
        check(game.repairOrder(id) == Result::Success, "Expected repair to succeed");
    }

    void testInventory()
    {
        Inventory player;
        Inventory merchant;
        check(player.addItem({"Fuse", 60, 2}), "Add a new item");
        check(player.addItem({"Fuse", 60, 3}), "Merge matching items");
        check(player.getItems().size() == 1, "No duplicate item");
        check(player.findItem("Fuse")->quantity == 5, "Merge quantities");
        check(merchant.findItem("Fuse") == nullptr, "Inventories are independent");
        check(!player.addItem({"Fuse", 30, 1}), "Reject conflicting price");
        check(!player.addItem({"Fuse", 60, -1}), "Reject negative stock");
        check(!player.addItem({"Fuse", 60, 100}), "Enforce stock limit");
        check(!player.removeItem("Fuse", 6), "Cannot remove unavailable stock");
        check(!player.removeItem("Fuse", -1), "Cannot remove a negative quantity");
        check(player.removeItem("Fuse", 5), "Remove exact quantity");
        check(player.findItem("Fuse")->quantity == 0, "Keep zero-stock catalogue entry");
        check(!player.removeItem("Missing", 1), "Reject missing item");
    }

    void testRules()
    {
        Workshop game;
        check(game.buyPart("Missing", 1) == Result::UnknownPart, "Unknown shop part");
        check(game.buyPart("Fuse", 0) == Result::InvalidQuantity, "Zero purchase");
        check(game.buyPart("Fuse", 100) == Result::StockLimit, "Huge purchase");
        check(game.buyPart("Battery", 3) == Result::InsufficientFunds, "Unaffordable purchase");
        check(game.getCash() == Workshop::startingCash, "Invalid purchases leave cash intact");
        check(game.repairOrder(99) == Result::UnknownOrder, "Unknown order");
        check(game.repairOrder(4) == Result::NotArrived, "Future order unavailable");
        check(game.repairOrder(1) == Result::MissingParts, "Missing recipe part");
        check(stock(game, "Fuse") == 1 && stock(game, "Capacitor") == 1,
              "Failed repair does not consume any parts");
        check(game.getHoursLeft() == 5 && game.getCash() == 900,
              "Failed repair does not consume time or change cash");

        check(game.buyPart("Capacitor", 1) == Result::Success, "Buy capacitor");
        check(game.getCash() == 820, "Correct purchase cost");
        check(game.repairOrder(1) == Result::Success, "Finish router");
        check(game.getCash() == 1240 && game.getHoursLeft() == 3,
              "Correct payment and time cost");
        check(stock(game, "Fuse") == 0 && stock(game, "Capacitor") == 0,
              "Correct parts consumed");
        check(game.repairOrder(1) == Result::OrderClosed, "No double payment");
        complete(game, 2);
        buyRequiredParts(game, 3);
        check(game.repairOrder(3) == Result::InsufficientTime, "Shift time enforced");
        check(stock(game, "Cooling fan") == 1, "No loss on time failure");

        check(game.endDay() == Result::Success, "Start next shift");
        check(game.getDay() == 2 && game.getHoursLeft() == 5, "Shift time resets");

        Workshop missed;
        check(missed.endDay() == Result::Success, "Close first day");
        check(missed.getOrders()[0].status == OrderStatus::Expired, "Deadline expires job");
        check(missed.repairOrder(1) == Result::OrderClosed, "Expired order cannot be repaired");
        while (!missed.isFinished())
            missed.endDay();
        check(missed.expiredCount() == 8, "All orders can expire");
        check(!missed.isSuccessful() && missed.getCash() == 900, "Failed week outcome");
        check(missed.buyPart("Fuse", 1) == Result::Finished, "Closed game blocks purchases");
        check(missed.endDay() == Result::Finished, "Closed game blocks time advance");

        for (const Order& order : game.getOrders())
        {
            std::set<std::string> names;
            for (const PartRequirement& part : order.parts)
            {
                check(names.insert(part.name).second, "Recipe has no duplicate part names");
                check(part.quantity > 0 && game.getInventory().findItem(part.name) != nullptr,
                      "Recipe references a valid part");
            }
        }
    }

    void testSuccessfulWeek()
    {
        Workshop game;
        complete(game, 1);
        complete(game, 2);
        game.endDay();
        complete(game, 3);
        complete(game, 4);
        game.endDay();
        complete(game, 5);
        complete(game, 6);
        game.endDay();
        complete(game, 7);
        game.endDay();
        complete(game, 8);
        check(game.isFinished(), "Full completion closes game");
        check(game.completedCount() == 8 && game.expiredCount() == 0, "Perfect week");
        check(game.getCash() == 3600, "Perfect week final balance");
        check(game.isSuccessful(), "Perfect week meets target");
    }

    void testSave()
    {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        auto path = std::filesystem::path("workshop-test-" + std::to_string(stamp) + ".save");

        Workshop game;
        complete(game, 1);
        game.endDay();
        check(game.buyPart("Battery", 2) == Result::Success, "Buy stock before save");
        std::string error;
        check(game.save(path, error), "Save progress");
        check(game.save(path, error), "Overwrite previous save");

        Workshop restored;
        check(restored.load(path, error), "Load progress");
        check(restored.getDay() == game.getDay(), "Round trip day");
        check(restored.getHoursLeft() == game.getHoursLeft(), "Round trip hours");
        check(restored.getCash() == game.getCash(), "Round trip cash");
        check(restored.completedCount() == game.completedCount(), "Round trip order status");
        check(stock(restored, "Battery") == 2, "Round trip inventory");
        check(restored.repairOrder(1) == Result::OrderClosed, "Loaded order cannot pay twice");

        { std::ofstream out(path); out << "WORKSHOP 1\n2 5 900\n"; }
        check(!restored.load(path, error) && !error.empty(), "Reject truncated save");
        check(restored.getCash() == game.getCash() && stock(restored, "Battery") == 2,
              "Failed load leaves current game unchanged");

        { std::ofstream out(path); out << "WORKSHOP 2\n"; }
        check(!restored.load(path, error), "Reject unsupported version");
        { std::ofstream out(path); out << "WORKSHOP 1\n-1 5 900\n"; }
        check(!restored.load(path, error), "Reject invalid day");
        { std::ofstream out(path); out << "WORKSHOP 1\n1 5 900\n\"Fuse\" -1\n"; }
        check(!restored.load(path, error), "Reject negative inventory");

        std::filesystem::remove(path);
        check(!restored.load(path, error), "Reject missing save");
    }
}

int main()
{
    try
    {
        testInventory();
        testRules();
        testSuccessfulWeek();
        testSave();
        std::cout << "PASS: " << checks << " checks\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
