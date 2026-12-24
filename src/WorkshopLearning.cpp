#include "Workshop.h"
#include "Localization.h"

#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace
{
    const std::filesystem::path savePath = "workshop.save";

    class Console
    {
    public:
        int run();

    private:
        Workshop game;
        Language language = loadLanguage();

        const char* t(const char* en, const char* ru) const { return text(language, en, ru); }
        bool readNumber(const char* prompt, int& value, int min, int max) const;
        const char* resultMessage(Result result) const;
        const char* statusName(OrderStatus status) const;
        void showInventory() const;
        void showOrders() const;
        void showStatus() const;
        void showMenu() const;
        bool buy();
        bool repair();
        bool endShift();
        bool changeLanguage();
        bool newGame();
        void saveOrLoad(bool save);
    };

    bool Console::readNumber(const char* prompt, int& value, int min, int max) const
    {
        std::string line;
        while (true)
        {
            std::cout << prompt;
            if (!std::getline(std::cin, line))
                return false;

            std::istringstream input(line);
            char extra;
            if (input >> value && !(input >> extra) && value >= min && value <= max)
                return true;

            std::cout << t("Enter a whole number from ", "Введите целое число от ")
                      << min << t(" to ", " до ") << max << ".\n";
        }
    }

    const char* Console::resultMessage(Result result) const
    {
        switch (result)
        {
        case Result::Success: return t("Done.", "Готово.");
        case Result::Finished: return t("The workshop is closed.", "Мастерская закрыта.");
        case Result::UnknownPart: return t("Unknown part.", "Неизвестная деталь.");
        case Result::InvalidQuantity: return t("Invalid quantity.", "Недопустимое количество.");
        case Result::StockLimit: return t("Stock limit reached.", "Превышен лимит склада.");
        case Result::InsufficientFunds: return t("Not enough cash.", "Недостаточно средств.");
        case Result::UnknownOrder: return t("Unknown order.", "Неизвестный заказ.");
        case Result::NotArrived: return t("This order has not arrived yet.", "Заказ ещё не поступил.");
        case Result::OrderClosed: return t("This order is already closed.", "Этот заказ уже закрыт.");
        case Result::InsufficientTime: return t("Not enough time left in this shift.", "Недостаточно времени в этой смене.");
        case Result::MissingParts: return t("Missing required parts.", "Не хватает необходимых деталей.");
        }
        return t("Unknown result.", "Неизвестный результат.");
    }

    const char* Console::statusName(OrderStatus status) const
    {
        switch (status)
        {
        case OrderStatus::Pending: return t("OPEN", "ОТКРЫТ");
        case OrderStatus::Completed: return t("DONE", "ВЫПОЛНЕН");
        case OrderStatus::Expired: return t("MISSED", "ПРОСРОЧЕН");
        }
        return t("UNKNOWN", "НЕИЗВЕСТНО");
    }

    void Console::showInventory() const
    {
        std::cout << t("\nPARTS COUNTER\n", "\nСКЛАД ДЕТАЛЕЙ\n");
        const auto& parts = game.getInventory().getItems();
        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            const Item& part = parts[i];
            std::cout << i + 1 << ". " << partLabel(language, part.name)
                      << t(" | Stock: ", " | Остаток: ") << part.quantity
                      << t(" | Unit price: ", " | Цена: ") << part.price << '\n';
        }
    }

    void Console::showOrders() const
    {
        std::cout << t("\nREPAIR DESK\n", "\nСТОЛ ЗАКАЗОВ\n");
        for (const Order& order : game.getOrders())
        {
            if (order.arrivalDay > game.getDay())
                continue;

            std::cout << "\n#" << order.id << "  " << deviceLabel(language, order.id, order.device)
                      << " [" << statusName(order.status) << "]\n"
                      << "    " << faultLabel(language, order.id, order.fault)
                      << t("\n    Due: day ", "\n    Срок: день ") << order.deadlineDay
                      << " | " << order.hours << t("h | Payment: ", " ч | Оплата: ")
                      << order.payment << '\n';
            if (order.status != OrderStatus::Pending)
                continue;

            int partsCost = 0;
            int missingCost = 0;
            for (const PartRequirement& requirement : order.parts)
            {
                const Item* part = game.getInventory().findItem(requirement.name);
                const int stock = part != nullptr ? part->quantity : 0;
                const int price = part != nullptr ? part->price : 0;
                partsCost += requirement.quantity * price;
                std::cout << "    " << partLabel(language, requirement.name) << " x" << requirement.quantity
                          << t(" (in stock: ", " (в наличии: ") << stock << ')';
                if (stock < requirement.quantity)
                {
                    const int deficit = requirement.quantity - stock;
                    missingCost += deficit * price;
                    std::cout << t("  MISSING ", "  НЕ ХВАТАЕТ ") << deficit;
                }
                std::cout << '\n';
            }
            std::cout << t("    Parts value: ", "    Стоимость деталей: ") << partsCost
                      << t(" | Gross margin: ", " | Валовая прибыль: ") << order.payment - partsCost
                      << t(" | To purchase: ", " | Нужно докупить на: ") << missingCost << '\n';
            if (order.hours > game.getHoursLeft())
                std::cout << t("    Not enough time today.\n", "    Сегодня не хватит времени.\n");
            else if (missingCost == 0)
                std::cout << t("    Ready to repair.\n", "    Всё готово к ремонту.\n");
            else if (missingCost > game.getCash())
                std::cout << t("    Not enough cash for missing parts.\n", "    Не хватает денег на недостающие детали.\n");
        }
    }

    bool Console::buy()
    {
        showInventory();
        const auto& parts = game.getInventory().getItems();
        int choice = 0;
        if (!readNumber(t("Part ID (0 = back): ", "Номер детали (0 = назад): "), choice, 0, static_cast<int>(parts.size())))
            return false;
        if (choice == 0)
            return true;

        int quantity = 0;
        if (!readNumber(t("Quantity (0 = back): ", "Количество (0 = назад): "), quantity, 0, Inventory::maxQuantity))
            return false;
        if (quantity == 0)
            return true;

        const Item& part = parts[static_cast<std::size_t>(choice - 1)];
        if (quantity > Inventory::maxQuantity - part.quantity)
        {
            std::cout << resultMessage(Result::StockLimit) << '\n';
            return true;
        }
        const int cost = part.price * quantity;
        if (cost > game.getCash())
        {
            std::cout << resultMessage(Result::InsufficientFunds) << '\n';
            return true;
        }

        std::cout << partLabel(language, part.name) << " x" << quantity
                  << t(" | Total: ", " | Всего: ") << cost
                  << t(" | Cash after purchase: ", " | Баланс после закупки: ")
                  << game.getCash() - cost << '\n';

        int confirm = 0;
        if (!readNumber(t("Buy? (1 = yes, 0 = no): ", "Купить? (1 = да, 0 = нет): "), confirm, 0, 1))
            return false;
        if (confirm == 1)
        {
            const std::string name = part.name;
            std::cout << resultMessage(game.buyPart(name, quantity)) << '\n';
        }
        return true;
    }

    bool Console::repair()
    {
        showOrders();
        int id = 0;
        if (!readNumber(t("Order ID (0 = back): ", "Номер заказа (0 = назад): "), id, 0,
                        static_cast<int>(game.getOrders().size())))
            return false;
        if (id == 0)
            return true;

        const Result result = game.repairOrder(id);
        std::cout << resultMessage(result) << '\n';
        if (result == Result::Success)
        {
            for (const Order& order : game.getOrders())
            {
                if (order.id != id)
                    continue;
                std::cout << deviceLabel(language, id, order.device) << t(" repaired. +", " | Ремонт завершён. +")
                          << order.payment << t(" credits | -", " кредитов | -")
                          << order.hours << t("h\n", " ч\n");
                break;
            }
        }
        return true;
    }

    bool Console::endShift()
    {
        int dueToday = 0;
        for (const Order& order : game.getOrders())
            if (order.status == OrderStatus::Pending && order.deadlineDay == game.getDay())
                ++dueToday;

        std::cout << t("Unused hours will be lost. Orders due today will expire: ",
                       "Оставшиеся часы сгорят. Заказов с истекающим сроком: ") << dueToday << ".\n";
        int confirm = 0;
        if (!readNumber(t("End shift? (1 = yes, 0 = no): ", "Завершить смену? (1 = да, 0 = нет): "), confirm, 0, 1))
            return false;
        if (confirm == 1)
        {
            const int previousDay = game.getDay();
            game.endDay();
            std::cout << t("Shift ", "Смена ") << previousDay << t(" closed. Newly missed: ", " закрыта. Просрочено за смену: ")
                      << dueToday << t(" | Cash: ", " | Баланс: ") << game.getCash() << '\n';
        }
        return true;
    }

    void Console::showStatus() const
    {
        std::cout << "\n=====================================================\n";
        if (game.isFinished())
        {
            std::cout << t("WEEK CLOSED | ", "НЕДЕЛЯ ЗАКРЫТА | ")
                      << (game.isSuccessful() ? t("TARGET MET", "ЦЕЛЬ ДОСТИГНУТА") : t("TARGET MISSED", "ЦЕЛЬ НЕ ДОСТИГНУТА"))
                      << t("\nFinal cash: ", "\nИтоговый баланс: ") << game.getCash()
                      << t(" | Repairs: ", " | Ремонтов: ") << game.completedCount()
                      << t(" | Missed: ", " | Просрочено: ") << game.expiredCount() << '\n';
        }
        else
        {
            std::cout << t("DAY ", "ДЕНЬ ") << game.getDay() << '/' << Workshop::totalDays
                      << t(" | Time left: ", " | Осталось: ") << game.getHoursLeft() << t("h", " ч")
                      << t(" | Cash: ", " | Баланс: ") << game.getCash() << '\n'
                      << t("Completed: ", "Выполнено: ") << game.completedCount()
                      << t(" | Missed: ", " | Просрочено: ") << game.expiredCount() << '\n';
        }
        std::cout << t("Goal: ", "Цель: ") << Workshop::targetRepairs
                  << t(" repairs and ", " ремонтов и ") << Workshop::targetCash
                  << t(" cash by closing.\n", " кредитов к закрытию.\n")
                  << "=====================================================\n";
    }

    void Console::showMenu() const
    {
        std::cout << t("1. Repair desk\n2. Inventory\n", "1. Стол заказов\n2. Склад\n");
        if (!game.isFinished())
            std::cout << t("3. Buy parts\n4. Complete repair\n5. End shift\n",
                           "3. Купить детали\n4. Выполнить ремонт\n5. Завершить смену\n");
        std::cout << t("6. Save game\n7. Load game\n", "6. Сохранить игру\n7. Загрузить игру\n")
                  << "8. Language / Язык\n"
                  << t("9. New game\n0. Exit\n", "9. Новая игра\n0. Выход\n");
    }

    bool Console::changeLanguage()
    {
        std::cout << "\nLANGUAGE / ЯЗЫК\n1. English\n2. Русский\n0. Back / Назад\n";
        int choice = 0;
        if (!readNumber("> ", choice, 0, 2))
            return false;
        if (choice != 0)
        {
            language = choice == 1 ? Language::English : Language::Russian;
            std::cout << t("Language: English.\n", "Язык: русский.\n");
            if (!saveLanguage(language))
                std::cout << t("Could not save language preference; this session is still updated.\n",
                               "Не удалось сохранить выбор языка; в текущей игре язык изменён.\n");
        }
        return true;
    }

    bool Console::newGame()
    {
        int confirm = 0;
        if (!readNumber(t("Start a new game? Unsaved progress will be lost (1 = yes, 0 = no): ",
                          "Начать заново? Несохранённый прогресс будет потерян (1 = да, 0 = нет): "),
                        confirm, 0, 1))
            return false;
        if (confirm == 1)
        {
            game = Workshop{};
            std::cout << t("New game started.\n", "Новая игра начата.\n");
        }
        return true;
    }

    void Console::saveOrLoad(bool save)
    {
        std::string error;
        const bool ok = save ? game.save(savePath, error) : game.load(savePath, error);
        if (ok)
            std::cout << (save ? t("Game saved.\n", "Игра сохранена.\n") : t("Game loaded.\n", "Игра загружена.\n"));
        else
        {
            // In Russian, use a localized explanation; keep implementation diagnostics in English.
            if (language == Language::Russian)
                std::cout << (save ? "Не удалось сохранить игру. " : "Не удалось загрузить игру. ")
                          << "Диагностика: ";
            std::cout << error << '\n';
        }
    }

    int Console::run()
    {
        std::cout << t("WORKSHOP / ELECTRONICS REPAIR\n", "WORKSHOP / РЕМОНТ ЭЛЕКТРОНИКИ\n")
                  << t("Five shifts. Eight customer orders. Keep the business running.\n",
                       "Пять смен. Восемь заказов. Сохрани мастерскую на плаву.\n")
                  << t("Plan repairs, buy parts and finish before deadlines.\n",
                       "Планируй ремонт, закупай детали и соблюдай сроки.\n");

        while (true)
        {
            showStatus();
            showMenu();
            int choice = 0;
            if (!readNumber("> ", choice, 0, 9) || choice == 0)
                break;

            if (game.isFinished() && choice >= 3 && choice <= 5)
            {
                std::cout << t("The workshop is closed. Start a new game or load a save.\n",
                               "Мастерская закрыта. Начни новую игру или загрузи сохранение.\n");
                continue;
            }

            if (choice == 1) showOrders();
            else if (choice == 2) showInventory();
            else if (choice == 3) { if (!buy()) break; }
            else if (choice == 4) { if (!repair()) break; }
            else if (choice == 5) { if (!endShift()) break; }
            else if (choice == 6 || choice == 7) saveOrLoad(choice == 6);
            else if (choice == 8) { if (!changeLanguage()) break; }
            else if (choice == 9) { if (!newGame()) break; }
        }
        std::cout << t("Workshop closed.\n", "Мастерская закрыта.\n");
        return 0;
    }
}

int main()
{
#ifdef _WIN32
    // UTF-8 source (MSVC /utf-8) and console output for Cyrillic. Numeric input only.
    SetConsoleOutputCP(CP_UTF8);
#endif
    return Console{}.run();
}
