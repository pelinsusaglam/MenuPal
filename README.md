# MenuPal

[![C11](https://img.shields.io/badge/C-11-blue.svg)](https://en.cppreference.com/w/c/11)
[![CI](https://github.com/pelinsusaglam/MenuPal/actions/workflows/ci.yml/badge.svg)](https://github.com/pelinsusaglam/MenuPal/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**MenuPal** is a modular, memory-safe **Restaurant Management & Order Tracking System** written in **C11**. It demonstrates practical applications of classic data structures—**Linked Lists**, **FIFO Queues**, **Stacks**, and **Binary Search Trees (BST)**—through an interactive CLI with separate **Customer** and **Admin** panels.

---

## Key Features

### Customer Panel
- **Browse Menu**: View all available dishes with item numbers, unit prices, and real-time stock counts.
- **Case-Insensitive Search**: Filter menu items by partial keyword (e.g., searching `"burger"` matches `Burger`, `Cheeseburger`, and `Veggie Burger`).
- **Multi-Item Ordering & Cart Validation**: Build a table order across multiple items with automatic duplicate-item merging, stock verification before commitment, and rollback on cancelled/invalid payments.
- **Payment Processing**: Pay via Credit Card (validated and masked on display) or Cash.
- **Table Bill Lookup**: View an itemized receipt and total for any table.

### Admin Panel
- **Password-Protected Access**: Configurable via `MENUPAL_ADMIN_PASSWORD` (defaults to `admin123` for local demos) with attempt limits.
- **Dynamic Menu Management**: Add new menu items or remove existing items without shifting existing item IDs.
- **Kitchen Order Queue (FIFO)**: Inspect pending orders and serve the next order in arrival sequence (`dequeue`), while preserving table billing records in the ledger.
- **Payment Analytics (BST)**: View credit card transactions sorted by card number via in-order BST traversal, with aggregated transaction counts, masked PANs (`****-****-****-4444`), and total Card vs. Cash revenue.

---

## Architecture & Data Structures

| Data Structure | Module | Role in MenuPal | Key Operations & Complexity |
| :--- | :--- | :--- | :--- |
| **Singly Linked List** | `menu.h` / `menu.c` | Dynamic menu catalog (`MenuList`, `Food`) | Insert tail $O(n)$, remove/lookup by ID $O(n)$, search $O(n)$ |
| **FIFO Queue** | `order_queue.h` / `order_queue.c` | Pending kitchen order pipeline (`OrderQueue`) | `enqueue` $O(1)$, `dequeue` $O(1)$, `peek` $O(1)$ |
| **Linked Ledger** | `order_queue.h` / `order_queue.c` | Persistent itemized billing per table (`OrderLedger`) | Append record $O(1)$, table bill lookup $O(n)$ |
| **Stack** | `nav_stack.h` / `nav_stack.c` | Panel navigation history & breadcrumbs (`NavStack`) | `push` $O(1)$, `pop` $O(1)$, `peek` $O(1)$ |
| **Binary Search Tree** | `payment_bst.h` / `payment_bst.c` | Credit card payment indexing & aggregation (`PaymentTracker`) | Insert/lookup $O(\log n)$ avg, in-order report $O(n)$ |

---

## Project Structure

```text
MenuPal/
├── .github/
│   └── workflows/
│       └── ci.yml              # GitHub Actions CI (GCC & Clang + ASan/UBSan)
├── include/
│   ├── menu.h                  # Menu linked list interface
│   ├── nav_stack.h             # Navigation stack & breadcrumbs interface
│   ├── order_queue.h           # Kitchen FIFO queue & billing ledger interface
│   ├── payment_bst.h           # Payment BST & revenue tracker interface
│   └── ui.h                    # Safe input parsing, color & terminal helpers
├── src/
│   ├── main.c                  # Application loop, Customer & Admin panels
│   ├── menu.c
│   ├── nav_stack.c
│   ├── order_queue.c
│   ├── payment_bst.c
│   └── ui.c
├── tests/
│   ├── test_datastructures.c   # Unit tests for all 4 data structures
│   └── smoke_test.sh           # End-to-end scripted CLI integration test
├── LICENSE                     # MIT License
├── Makefile                    # Strict C11 build, test, and sanitizer targets
└── README.md
```

---

## Getting Started

### Prerequisites
- A C11-compatible compiler (`gcc` or `clang`)
- `make`

### Build & Run
```bash
# Build the application (compiled with -std=c11 -Wall -Wextra -Wpedantic -Werror)
make

# Run interactively
make run
```

### Environment Variables
| Variable | Description | Default |
| :--- | :--- | :--- |
| `MENUPAL_ADMIN_PASSWORD` | Password required for the Admin Panel | `admin123` |
| `NO_COLOR` | Disable ANSI terminal colors when set | Unset (auto-detected via `isatty`) |

---

## Testing & Memory Safety

MenuPal includes unit tests for every data structure and an end-to-end CLI smoke test, verified under **AddressSanitizer (`ASan`)** and **UndefinedBehaviorSanitizer (`UBSan`)**:

```bash
# Run unit tests and CLI smoke test
make test

# Build and run all tests under ASan + UBSan
make sanitize
```

---

## Sample CLI Session

```text
============================================================
   __  __                  ____        _
  |  \/  | ___ _ __  _   _|  _ \ __ _ | |
  | |\/| |/ _ \ '_ \| | | | |_) / _` || |
  | |  | |  __/ | | | |_| |  __/ (_| || |
  |_|  |_|\___|_| |_|\__,_|_|   \__,_||_|
============================================================
  Restaurant Management & Order Tracking System

[Location: Home > Customer Panel]
Search Results for 'burger':
+----------+----------------------+------------+----------+
| Food No. | Food Name            | Price ($)  | Stock    |
+----------+----------------------+------------+----------+
| 1        | Burger               |       6.99 | 30       |
| 2        | Cheeseburger         |       8.99 | 30       |
| 3        | Veggie Burger        |       7.49 | 30       |
+----------+----------------------+------------+----------+

Order Summary (Table 5):
  - Burger               x2    $13.98
  - French Fries         x1    $3.49
Total amount to pay: $17.47
Payment received via Credit Card (****-****-****-4444). Total: $17.47
Order queued for the kitchen! Thank you.

[Location: Home > Admin Panel]
Pending Kitchen Queue (2 item(s)):
+----------+----------+----------------------+----------+------------+
| Order ID | Table    | Food Name            | Quantity | Subtotal   |
+----------+----------+----------------------+----------+------------+
| 1        | 5        | Burger               | 2        |      13.98 |
| 2        | 5        | French Fries         | 1        |       3.49 |
+----------+----------+----------------------+----------+------------+

Credit Card Payments (BST In-Order):
+-----------------------+--------------+--------------+
| Card (Masked)         | Transactions | Total ($)    |
+-----------------------+--------------+--------------+
| ****-****-****-4444   | 1            |        17.47 |
+-----------------------+--------------+--------------+
Card Revenue : $17.47 (1 tx)
Cash Revenue : $0.00 (0 tx)
Total Revenue: $17.47
```

---

## License

This project is licensed under the [MIT License](LICENSE).
