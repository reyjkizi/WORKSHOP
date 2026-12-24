# Technical design

WORKSHOP is a small deterministic management game. The priority is to make game rules predictable and testable rather than to introduce a framework for a console-sized project.

## Ownership and state

[`Workshop`](../src/Workshop.h) owns the current balance, day, working hours, inventory and orders. [`Inventory`](../src/Inventory.h) owns its vector of items. `Item` and `Order` are data structures; the two stateful classes expose operations that enforce their rules.

The console calls these operations and renders the returned result. It never directly modifies the game's balance or the inventory's underlying vector. This makes it possible to test a repair without launching the console or reading simulated keyboard input.

## All-or-nothing repairs

See [`Workshop::repairOrder`](../src/Workshop.cpp).

A repair checks that the order exists, has arrived, remains open, has sufficient shift time and has **every required part** before it removes anything. Then all required stock is consumed, time is deducted, payment is credited and the order is marked complete.

Consider the initial router order: if one capacitor is missing, the fuse in stock must not disappear. Otherwise a failed action would make the player worse off even though no repair occurred. The core tests verify both missing-part and insufficient-time cases and check that a completed order does not pay again.

A recipe contains each part type only once; a regression check guards that assumption.

## Currency and game balance

Prices and payments are integer credits, so the balance has no floating-point rounding errors. Costs are charged when parts are purchased, not when a stocked part is consumed. The order view distinguishes its total part value and gross margin from the cash needed to buy missing stock.

Purchasing confirm/cancel is a console concern; the authoritative funds and stock-limit checks still belong to `Workshop::buyPart`.

## Persistence and localization

[`SaveGame.cpp`](../src/SaveGame.cpp) reads a versioned text format into a temporary workshop and validates the values and order statuses before replacing the current game. Invalid or truncated data leaves the previous state intact.

In version 1.1, [`Localization.cpp`](../src/Localization.cpp) translates presentation strings while leaving the part identifiers and save data unchanged. For example, the inventory still identifies `Battery` regardless of whether the screen displays "Battery" or "Аккумулятор". Language preference is stored in a separate file. An existing version 1 save was loaded and saved again in the Russian interface; its state and bytes were unchanged.

## Verification

- [Core tests](../tests/WorkshopTests.cpp): 119 assertions covering inventory ownership, invalid actions, time and deadline rules, a successful game and persistence.
- [Console smoke test](../tests/ConsoleSmoke.cmake): uses the real executable to check purchase confirmation, changing language, saving, loading, and restarting.
- [Recorded walkthrough](demo.txt): a full successful week ending with 8 completed repairs, 3,600 credits and no missed orders.

## Scope and trade-offs

Fixed order recipes and a five-day schedule keep balancing reproducible. A more elaborate game could add data-driven order generation or a graphical interface, but neither is necessary to demonstrate these mechanics. Localization uses a small translation table rather than an external library; if the catalogue grows, moving the text and order data into resource files would make additions easier.
