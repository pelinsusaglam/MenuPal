#ifndef MENUPAL_MENU_H
#define MENUPAL_MENU_H

#include <stdbool.h>
#include <stddef.h>

#define MENU_NAME_MAX 64

typedef struct Food {
    int foodNo;
    char name[MENU_NAME_MAX];
    double price;
    int stock;
    struct Food *next;
} Food;

typedef struct {
    Food *head;
    int nextFoodNo;
    size_t count;
} MenuList;

/** Initializes an empty menu linked list. */
void menuInit(MenuList *menu);

/** Populates the menu with default restaurant items. */
void menuSeedDefaults(MenuList *menu);

/**
 * Adds a food item to the end of the menu linked list.
 * Returns the assigned foodNo on success, or -1 on invalid input / OOM.
 */
int menuAddFood(MenuList *menu, const char *name, double price, int stock);

/** Removes the food item matching foodNo without shifting existing IDs. */
bool menuRemoveFood(MenuList *menu, int foodNo);

/** Finds a food item by its unique foodNo, or returns NULL if not found. */
Food *menuFindById(const MenuList *menu, int foodNo);

/**
 * Performs a case-insensitive substring search by name.
 * Populates results[] up to maxResults and returns total matches found.
 */
size_t menuSearchByName(const MenuList *menu, const char *query,
                        const Food *results[], size_t maxResults);

/** Prints the formatted menu table to stdout. */
void menuPrint(const MenuList *menu, bool useColor);

/** Frees all nodes in the menu linked list. */
void menuFree(MenuList *menu);

#endif /* MENUPAL_MENU_H */
