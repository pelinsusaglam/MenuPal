#include "menu.h"
#include "nav_stack.h"
#include "order_queue.h"
#include "payment_bst.h"
#include "ui.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_ADMIN_PASSWORD "admin123"
#define MAX_CART_ITEMS 64
#define MAX_SEARCH_RESULTS 64

typedef struct {
    MenuList menu;
    OrderQueue queue;
    OrderLedger ledger;
    NavStack nav;
    PaymentTracker payments;
    bool useColor;
} AppState;

typedef struct {
    int foodNo;
    int quantity;
} CartItem;

static const char *getAdminPassword(void) {
    const char *envPass = getenv("MENUPAL_ADMIN_PASSWORD");
    if (envPass != NULL && envPass[0] != '\0') {
        return envPass;
    }
    return DEFAULT_ADMIN_PASSWORD;
}

static bool handlePlaceOrder(AppState *app) {
    int tableNo = 0;
    if (!uiReadInt("\nEnter table number (0 to cancel): ", &tableNo)) {
        return false;
    }
    if (tableNo == 0) {
        printf("Order cancelled.\n");
        return true;
    }
    if (tableNo < 0) {
        printf("Table number must be positive.\n");
        return true;
    }

    CartItem cart[MAX_CART_ITEMS];
    size_t cartCount = 0;

    while (true) {
        int foodNo = 0;
        if (!uiReadInt("\nEnter food number to add (0 to finish selecting): ", &foodNo)) {
            return false;
        }
        if (foodNo == 0) {
            break;
        }

        const Food *food = menuFindById(&app->menu, foodNo);
        if (food == NULL) {
            printf("Food #%d was not found on the menu.\n", foodNo);
            continue;
        }
        if (food->stock <= 0) {
            printf("Sorry, '%s' is currently out of stock.\n", food->name);
            continue;
        }

        int quantity = 0;
        if (!uiReadInt("Enter quantity: ", &quantity)) {
            return false;
        }
        if (quantity <= 0) {
            printf("Quantity must be greater than zero.\n");
            continue;
        }

        /* Merge with existing cart line if already selected */
        int existingIdx = -1;
        int alreadyInCart = 0;
        for (size_t i = 0; i < cartCount; i++) {
            if (cart[i].foodNo == foodNo) {
                existingIdx = (int)i;
                alreadyInCart = cart[i].quantity;
                break;
            }
        }

        if (alreadyInCart + quantity > food->stock) {
            printf("Insufficient stock for '%s'. Available: %d, in cart: %d.\n",
                   food->name, food->stock, alreadyInCart);
            continue;
        }

        if (existingIdx >= 0) {
            cart[existingIdx].quantity += quantity;
        } else {
            if (cartCount >= MAX_CART_ITEMS) {
                printf("Cart is full (max %d distinct items).\n", MAX_CART_ITEMS);
                break;
            }
            cart[cartCount].foodNo = foodNo;
            cart[cartCount].quantity = quantity;
            cartCount++;
        }

        printf("Added %d x %s to cart.\n", quantity, food->name);
    }

    if (cartCount == 0) {
        printf("\nNo items selected. Order cancelled.\n");
        return true;
    }

    double totalAmount = 0.0;
    printf("\nOrder Summary (Table %d):\n", tableNo);
    for (size_t i = 0; i < cartCount; i++) {
        const Food *food = menuFindById(&app->menu, cart[i].foodNo);
        if (food != NULL) {
            double lineTotal = food->price * cart[i].quantity;
            totalAmount += lineTotal;
            printf("  - %-20s x%-3d  $%.2f\n", food->name, cart[i].quantity, lineTotal);
        }
    }
    printf("Total amount to pay: $%.2f\n", totalAmount);

    printf("\nPayment Options:\n");
    printf("1. Credit Card\n");
    printf("2. Cash\n");
    printf("0. Cancel Order\n");

    int paymentChoice = -1;
    if (!uiReadInt("Enter payment choice: ", &paymentChoice)) {
        return false;
    }

    if (paymentChoice == 0) {
        printf("Order cancelled. Stock was not modified.\n");
        return true;
    } else if (paymentChoice == 1) {
        char cardInput[64];
        if (!uiReadLine("Enter credit card number (12-19 digits): ", cardInput, sizeof(cardInput))) {
            return false;
        }
        if (!paymentRecordCard(&app->payments, cardInput, totalAmount)) {
            printf("Invalid credit card number. Order cancelled.\n");
            return true;
        }
        char masked[32];
        char normalized[PAYMENT_CARD_MAX];
        paymentNormalizeCard(cardInput, normalized, sizeof(normalized));
        paymentMaskCard(normalized, masked, sizeof(masked));
        printf("Payment received via Credit Card (%s). Total: $%.2f\n", masked, totalAmount);
    } else if (paymentChoice == 2) {
        paymentRecordCash(&app->payments, totalAmount);
        printf("Payment received via Cash. Total: $%.2f\n", totalAmount);
    } else {
        printf("Invalid payment choice. Order cancelled.\n");
        return true;
    }

    /* Commit stock deduction, kitchen queue enqueue, and billing ledger after payment */
    for (size_t i = 0; i < cartCount; i++) {
        Food *food = menuFindById(&app->menu, cart[i].foodNo);
        if (food != NULL) {
            food->stock -= cart[i].quantity;
            int orderId = app->queue.nextOrderId;
            queueEnqueue(&app->queue, tableNo, food->foodNo, food->name, food->price, cart[i].quantity);
            ledgerRecord(&app->ledger, orderId, tableNo, food->foodNo, food->name, food->price, cart[i].quantity);
        }
    }

    printf("Order queued for the kitchen! Thank you.\n");
    return true;
}

static bool handleSearchFood(const AppState *app) {
    char query[MENU_NAME_MAX];
    if (!uiReadLine("\nEnter food name or keyword to search: ", query, sizeof(query))) {
        return false;
    }
    if (query[0] == '\0') {
        printf("Search query cannot be empty.\n");
        return true;
    }

    const Food *matches[MAX_SEARCH_RESULTS];
    size_t totalMatches = menuSearchByName(&app->menu, query, matches, MAX_SEARCH_RESULTS);

    printf("\nSearch Results for '%s':\n", query);
    if (totalMatches == 0) {
        printf("No matching items found.\n");
        return true;
    }

    printf("+----------+----------------------+------------+----------+\n");
    printf("| %-8s | %-20s | %-10s | %-8s |\n", "Food No.", "Food Name", "Price ($)", "Stock");
    printf("+----------+----------------------+------------+----------+\n");
    size_t displayCount = totalMatches < MAX_SEARCH_RESULTS ? totalMatches : MAX_SEARCH_RESULTS;
    for (size_t i = 0; i < displayCount; i++) {
        printf("| %-8d | %-20s | %10.2f | %-8d |\n",
               matches[i]->foodNo, matches[i]->name, matches[i]->price, matches[i]->stock);
    }
    printf("+----------+----------------------+------------+----------+\n");
    return true;
}

static bool runCustomerPanel(AppState *app) {
    stackPush(&app->nav, NAV_CUSTOMER);

    while (true) {
        stackPrintBreadcrumb(&app->nav, app->useColor);
        printf("\nCustomer Options:\n");
        printf("1. Show Menu\n");
        printf("2. Place Order\n");
        printf("3. Search Food by Name\n");
        printf("4. View Table Bill\n");
        printf("0. Back\n");

        int choice = -1;
        if (!uiReadInt("Enter your choice: ", &choice)) {
            stackPop(&app->nav, NULL);
            return false;
        }

        switch (choice) {
            case 1:
                menuPrint(&app->menu, app->useColor);
                break;
            case 2:
                if (!handlePlaceOrder(app)) {
                    stackPop(&app->nav, NULL);
                    return false;
                }
                break;
            case 3:
                if (!handleSearchFood(app)) {
                    stackPop(&app->nav, NULL);
                    return false;
                }
                break;
            case 4: {
                int tableNo = 0;
                if (!uiReadInt("\nEnter table number: ", &tableNo)) {
                    stackPop(&app->nav, NULL);
                    return false;
                }
                if (tableNo <= 0) {
                    printf("Table number must be positive.\n");
                } else {
                    ledgerPrintTableBill(&app->ledger, tableNo, app->useColor);
                }
                break;
            }
            case 0:
                stackPop(&app->nav, NULL);
                return true;
            default:
                printf("\nInvalid choice!\n");
                break;
        }
    }
}

static bool authenticateAdmin(void) {
    const char *expected = getAdminPassword();
    char password[64];

    for (int attempt = 1; attempt <= 3; attempt++) {
        if (!uiReadLine("\nEnter admin password (or 'back' to return): ", password, sizeof(password))) {
            return false;
        }
        if (strcmp(password, "back") == 0) {
            return false;
        }
        if (strcmp(password, expected) == 0) {
            printf("Admin login successful!\n");
            return true;
        }
        printf("Invalid password (%d/3 attempts used).\n", attempt);
    }

    printf("Too many failed login attempts. Returning to Home.\n");
    return false;
}

static bool runAdminPanel(AppState *app) {
    if (!authenticateAdmin()) {
        return !feof(stdin);
    }

    stackPush(&app->nav, NAV_ADMIN);

    while (true) {
        stackPrintBreadcrumb(&app->nav, app->useColor);
        printf("\nAdmin Options:\n");
        printf("1. Show Menu\n");
        printf("2. Add Food Item\n");
        printf("3. Remove Food Item\n");
        printf("4. View Kitchen Queue\n");
        printf("5. Serve Next Kitchen Order (Dequeue)\n");
        printf("6. Show Bill for Table\n");
        printf("7. Show Payment Records (BST)\n");
        printf("0. Back (Logout)\n");

        int choice = -1;
        if (!uiReadInt("Enter your choice: ", &choice)) {
            stackPop(&app->nav, NULL);
            return false;
        }

        switch (choice) {
            case 1:
                menuPrint(&app->menu, app->useColor);
                break;
            case 2: {
                char name[MENU_NAME_MAX];
                double price = 0.0;
                int stock = 0;

                if (!uiReadLine("\nEnter food name: ", name, sizeof(name))) {
                    stackPop(&app->nav, NULL);
                    return false;
                }
                if (name[0] == '\0') {
                    printf("Food name cannot be empty.\n");
                    break;
                }
                if (!uiReadDouble("Enter price ($): ", &price)) {
                    stackPop(&app->nav, NULL);
                    return false;
                }
                if (!uiReadInt("Enter initial stock: ", &stock)) {
                    stackPop(&app->nav, NULL);
                    return false;
                }

                int assignedId = menuAddFood(&app->menu, name, price, stock);
                if (assignedId > 0) {
                    printf("Added '%s' as Food #%d ($%.2f, stock: %d).\n",
                           name, assignedId, price, stock);
                } else {
                    printf("Failed to add food item (price and stock must be non-negative).\n");
                }
                break;
            }
            case 3: {
                int foodNo = 0;
                if (!uiReadInt("\nEnter food number to remove: ", &foodNo)) {
                    stackPop(&app->nav, NULL);
                    return false;
                }
                if (menuRemoveFood(&app->menu, foodNo)) {
                    printf("Food #%d removed successfully.\n", foodNo);
                } else {
                    printf("Food #%d not found.\n", foodNo);
                }
                break;
            }
            case 4:
                queuePrint(&app->queue, app->useColor);
                break;
            case 5: {
                OrderNode served;
                if (queueDequeue(&app->queue, &served)) {
                    printf("\nServed Order #%d -> Table %d: %d x %s ($%.2f)\n",
                           served.orderId, served.tableNo, served.quantity,
                           served.foodName, served.unitPrice * served.quantity);
                } else {
                    printf("\nKitchen queue is empty; no orders to serve.\n");
                }
                break;
            }
            case 6: {
                int tableNo = 0;
                if (!uiReadInt("\nEnter table number to show bill: ", &tableNo)) {
                    stackPop(&app->nav, NULL);
                    return false;
                }
                if (tableNo <= 0) {
                    printf("Table number must be positive.\n");
                } else {
                    ledgerPrintTableBill(&app->ledger, tableNo, app->useColor);
                }
                break;
            }
            case 7:
                paymentPrintReport(&app->payments, app->useColor);
                break;
            case 0:
                stackPop(&app->nav, NULL);
                return true;
            default:
                printf("\nInvalid choice!\n");
                break;
        }
    }
}

int main(void) {
    AppState app;
    menuInit(&app.menu);
    queueInit(&app.queue);
    ledgerInit(&app.ledger);
    stackInit(&app.nav);
    paymentInit(&app.payments);
    app.useColor = uiShouldUseColor();

    menuSeedDefaults(&app.menu);
    stackPush(&app.nav, NAV_HOME);

    uiPrintBanner(app.useColor);

    bool running = true;
    while (running) {
        stackPrintBreadcrumb(&app.nav, app.useColor);
        printf("Welcome to MenuPal! Please select a panel:\n");
        printf("1. Customer Panel\n");
        printf("2. Admin Panel\n");
        printf("0. Exit\n");

        int userType = -1;
        if (!uiReadInt("Enter your choice: ", &userType)) {
            break;
        }

        switch (userType) {
            case 1:
                running = runCustomerPanel(&app);
                break;
            case 2:
                running = runAdminPanel(&app);
                break;
            case 0:
                running = false;
                break;
            default:
                printf("\nInvalid choice!\n");
                break;
        }
    }

    printf("\nGoodbye! Cleaning up resources...\n");
    stackFree(&app.nav);
    paymentFree(&app.payments);
    ledgerFree(&app.ledger);
    queueFree(&app.queue);
    menuFree(&app.menu);
    return 0;
}
