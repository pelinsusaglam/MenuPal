#include "menu.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>

void menuInit(MenuList *menu) {
    if (menu == NULL) {
        return;
    }
    menu->head = NULL;
    menu->nextFoodNo = 1;
    menu->count = 0;
}

int menuAddFood(MenuList *menu, const char *name, double price, int stock) {
    if (menu == NULL || name == NULL || name[0] == '\0' || price < 0.0 || stock < 0) {
        return -1;
    }

    Food *node = (Food *)malloc(sizeof(Food));
    if (node == NULL) {
        return -1;
    }

    node->foodNo = menu->nextFoodNo++;
    snprintf(node->name, sizeof(node->name), "%s", name);
    node->price = price;
    node->stock = stock;
    node->next = NULL;

    if (menu->head == NULL) {
        menu->head = node;
    } else {
        Food *tail = menu->head;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = node;
    }

    menu->count++;
    return node->foodNo;
}

bool menuRemoveFood(MenuList *menu, int foodNo) {
    if (menu == NULL || menu->head == NULL) {
        return false;
    }

    Food *curr = menu->head;
    Food *prev = NULL;

    while (curr != NULL) {
        if (curr->foodNo == foodNo) {
            if (prev == NULL) {
                menu->head = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr);
            menu->count--;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }

    return false;
}

Food *menuFindById(const MenuList *menu, int foodNo) {
    if (menu == NULL) {
        return NULL;
    }

    Food *curr = menu->head;
    while (curr != NULL) {
        if (curr->foodNo == foodNo) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

size_t menuSearchByName(const MenuList *menu, const char *query,
                        const Food *results[], size_t maxResults) {
    if (menu == NULL || query == NULL || query[0] == '\0') {
        return 0;
    }

    size_t found = 0;
    const Food *curr = menu->head;
    while (curr != NULL) {
        if (uiContainsIgnoreCase(curr->name, query)) {
            if (results != NULL && found < maxResults) {
                results[found] = curr;
            }
            found++;
        }
        curr = curr->next;
    }
    return found;
}

void menuPrint(const MenuList *menu, bool useColor) {
    if (menu == NULL || menu->head == NULL) {
        printf("\nMenu is currently empty.\n");
        return;
    }

    if (useColor) {
        printf("%s", UI_COLOR_BLUE);
    }
    printf("\n+----------+----------------------+------------+----------+\n");
    printf("| %-8s | %-20s | %-10s | %-8s |\n", "Food No.", "Food Name", "Price ($)", "Stock");
    printf("+----------+----------------------+------------+----------+\n");

    const Food *curr = menu->head;
    while (curr != NULL) {
        printf("| %-8d | %-20s | %10.2f | %-8d |\n",
               curr->foodNo, curr->name, curr->price, curr->stock);
        curr = curr->next;
    }

    printf("+----------+----------------------+------------+----------+\n");
    if (useColor) {
        printf("%s", UI_COLOR_RESET);
    }
}

void menuSeedDefaults(MenuList *menu) {
    static const struct {
        const char *name;
        double price;
        int stock;
    } defaults[] = {
        {"Burger", 6.99, 30},
        {"Cheeseburger", 8.99, 30},
        {"Veggie Burger", 7.49, 30},
        {"Sandwich", 6.49, 20},
        {"Margherita Pizza", 9.99, 20},
        {"Chicken Nuggets", 5.49, 100},
        {"French Fries", 3.49, 100},
        {"Onion Rings", 3.99, 100},
        {"Mozzarella Sticks", 4.99, 80},
        {"Soda", 2.49, 40},
        {"Iced Tea", 3.99, 47},
        {"Milkshake", 3.99, 50},
        {"Bottled Water", 1.49, 60},
        {"Chocolate Cookies", 1.99, 50},
        {"Apple Pie", 2.49, 20},
        {"Ice Cream", 3.49, 35}
    };

    size_t total = sizeof(defaults) / sizeof(defaults[0]);
    for (size_t i = 0; i < total; i++) {
        menuAddFood(menu, defaults[i].name, defaults[i].price, defaults[i].stock);
    }
}

void menuFree(MenuList *menu) {
    if (menu == NULL) {
        return;
    }

    Food *curr = menu->head;
    while (curr != NULL) {
        Food *next = curr->next;
        free(curr);
        curr = next;
    }
    menu->head = NULL;
    menu->count = 0;
}
