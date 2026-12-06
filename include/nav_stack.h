#ifndef MENUPAL_NAV_STACK_H
#define MENUPAL_NAV_STACK_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    NAV_HOME = 0,
    NAV_CUSTOMER = 1,
    NAV_ADMIN = 2
} NavScreen;

typedef struct StackNode {
    NavScreen screen;
    struct StackNode *next;
} StackNode;

typedef struct {
    StackNode *top;
    size_t depth;
} NavStack;

/** Initializes an empty navigation stack. */
void stackInit(NavStack *stack);

/** Pushes a screen onto the top of the navigation stack. */
bool stackPush(NavStack *stack, NavScreen screen);

/** Pops the top screen into outScreen (if non-NULL). Returns false if empty. */
bool stackPop(NavStack *stack, NavScreen *outScreen);

/** Peeks at the top screen without removing it. */
bool stackPeek(const NavStack *stack, NavScreen *outScreen);

/** Returns true when the navigation stack is empty. */
bool stackIsEmpty(const NavStack *stack);

/** Maps a NavScreen enum to its display name. */
const char *stackScreenName(NavScreen screen);

/** Prints the current navigation breadcrumb (root -> current). */
void stackPrintBreadcrumb(const NavStack *stack, bool useColor);

/** Frees all nodes in the navigation stack. */
void stackFree(NavStack *stack);

#endif /* MENUPAL_NAV_STACK_H */
