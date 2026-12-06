#include "nav_stack.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>

void stackInit(NavStack *stack) {
    if (stack == NULL) {
        return;
    }
    stack->top = NULL;
    stack->depth = 0;
}

bool stackPush(NavStack *stack, NavScreen screen) {
    if (stack == NULL) {
        return false;
    }

    StackNode *node = (StackNode *)malloc(sizeof(StackNode));
    if (node == NULL) {
        return false;
    }

    node->screen = screen;
    node->next = stack->top;
    stack->top = node;
    stack->depth++;
    return true;
}

bool stackPop(NavStack *stack, NavScreen *outScreen) {
    if (stack == NULL || stack->top == NULL) {
        return false;
    }

    StackNode *temp = stack->top;
    if (outScreen != NULL) {
        *outScreen = temp->screen;
    }

    stack->top = temp->next;
    free(temp);
    stack->depth--;
    return true;
}

bool stackPeek(const NavStack *stack, NavScreen *outScreen) {
    if (stack == NULL || stack->top == NULL) {
        return false;
    }
    if (outScreen != NULL) {
        *outScreen = stack->top->screen;
    }
    return true;
}

bool stackIsEmpty(const NavStack *stack) {
    return stack == NULL || stack->top == NULL;
}

const char *stackScreenName(NavScreen screen) {
    switch (screen) {
        case NAV_HOME:
            return "Home";
        case NAV_CUSTOMER:
            return "Customer Panel";
        case NAV_ADMIN:
            return "Admin Panel";
        default:
            return "Unknown";
    }
}

static void printStackRecursive(const StackNode *node) {
    if (node == NULL) {
        return;
    }
    if (node->next != NULL) {
        printStackRecursive(node->next);
        printf(" > ");
    }
    printf("%s", stackScreenName(node->screen));
}

void stackPrintBreadcrumb(const NavStack *stack, bool useColor) {
    if (stack == NULL || stack->top == NULL) {
        return;
    }

    if (useColor) {
        printf("%s", UI_COLOR_CYAN);
    }
    printf("\n[Location: ");
    printStackRecursive(stack->top);
    printf("]\n");
    if (useColor) {
        printf("%s", UI_COLOR_RESET);
    }
}

void stackFree(NavStack *stack) {
    if (stack == NULL) {
        return;
    }

    StackNode *curr = stack->top;
    while (curr != NULL) {
        StackNode *next = curr->next;
        free(curr);
        curr = next;
    }
    stack->top = NULL;
    stack->depth = 0;
}
