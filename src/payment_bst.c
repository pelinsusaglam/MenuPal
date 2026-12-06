#include "payment_bst.h"
#include "ui.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void paymentInit(PaymentTracker *tracker) {
    if (tracker == NULL) {
        return;
    }
    tracker->root = NULL;
    tracker->cardTotal = 0.0;
    tracker->cardTxCount = 0;
    tracker->cashTotal = 0.0;
    tracker->cashTxCount = 0;
}

bool paymentNormalizeCard(const char *rawInput, char *normalizedOut, size_t outSize) {
    if (rawInput == NULL || normalizedOut == NULL || outSize < 20) {
        return false;
    }

    size_t digits = 0;
    for (size_t i = 0; rawInput[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)rawInput[i];
        if (isdigit(ch)) {
            if (digits >= 19 || digits + 1 >= outSize) {
                return false;
            }
            normalizedOut[digits++] = (char)ch;
        } else if (ch != '-' && ch != ' ') {
            return false;
        }
    }

    if (digits < 12) {
        return false;
    }

    normalizedOut[digits] = '\0';
    return true;
}

void paymentMaskCard(const char *cardNumber, char *maskedOut, size_t outSize) {
    if (cardNumber == NULL || maskedOut == NULL || outSize == 0) {
        return;
    }

    size_t len = strlen(cardNumber);
    if (len <= 4) {
        snprintf(maskedOut, outSize, "%s", cardNumber);
        return;
    }

    const char *last4 = cardNumber + (len - 4);
    snprintf(maskedOut, outSize, "****-****-****-%s", last4);
}

static PaymentNode *insertBstNode(PaymentNode *root, const char *normalizedCard,
                                  double amount, bool *insertedOrUpdated) {
    if (root == NULL) {
        PaymentNode *node = (PaymentNode *)malloc(sizeof(PaymentNode));
        if (node == NULL) {
            *insertedOrUpdated = false;
            return NULL;
        }
        snprintf(node->creditCardNumber, sizeof(node->creditCardNumber), "%s", normalizedCard);
        node->totalAmount = amount;
        node->txCount = 1;
        node->left = NULL;
        node->right = NULL;
        *insertedOrUpdated = true;
        return node;
    }

    int cmp = strcmp(normalizedCard, root->creditCardNumber);
    if (cmp < 0) {
        root->left = insertBstNode(root->left, normalizedCard, amount, insertedOrUpdated);
    } else if (cmp > 0) {
        root->right = insertBstNode(root->right, normalizedCard, amount, insertedOrUpdated);
    } else {
        /* Same card used again: accumulate total and transaction count */
        root->totalAmount += amount;
        root->txCount += 1;
        *insertedOrUpdated = true;
    }
    return root;
}

bool paymentRecordCard(PaymentTracker *tracker, const char *rawCardNumber, double amount) {
    if (tracker == NULL || amount <= 0.0) {
        return false;
    }

    char normalized[PAYMENT_CARD_MAX];
    if (!paymentNormalizeCard(rawCardNumber, normalized, sizeof(normalized))) {
        return false;
    }

    bool ok = false;
    tracker->root = insertBstNode(tracker->root, normalized, amount, &ok);
    if (ok) {
        tracker->cardTotal += amount;
        tracker->cardTxCount++;
    }
    return ok;
}

void paymentRecordCash(PaymentTracker *tracker, double amount) {
    if (tracker == NULL || amount <= 0.0) {
        return;
    }
    tracker->cashTotal += amount;
    tracker->cashTxCount++;
}

const PaymentNode *paymentFindCard(const PaymentTracker *tracker, const char *rawCardNumber) {
    if (tracker == NULL) {
        return NULL;
    }

    char normalized[PAYMENT_CARD_MAX];
    if (!paymentNormalizeCard(rawCardNumber, normalized, sizeof(normalized))) {
        return NULL;
    }

    const PaymentNode *curr = tracker->root;
    while (curr != NULL) {
        int cmp = strcmp(normalized, curr->creditCardNumber);
        if (cmp == 0) {
            return curr;
        }
        curr = (cmp < 0) ? curr->left : curr->right;
    }
    return NULL;
}

static void printBstInOrder(const PaymentNode *node) {
    if (node == NULL) {
        return;
    }
    printBstInOrder(node->left);

    char masked[32];
    paymentMaskCard(node->creditCardNumber, masked, sizeof(masked));
    printf("| %-21s | %-12d | %12.2f |\n",
           masked, node->txCount, node->totalAmount);

    printBstInOrder(node->right);
}

void paymentPrintReport(const PaymentTracker *tracker, bool useColor) {
    if (tracker == NULL) {
        return;
    }

    if (useColor) {
        printf("%s", UI_COLOR_GREEN);
    }
    printf("\nCredit Card Payments (BST In-Order):\n");
    printf("+-----------------------+--------------+--------------+\n");
    printf("| %-21s | %-12s | %-12s |\n", "Card (Masked)", "Transactions", "Total ($)");
    printf("+-----------------------+--------------+--------------+\n");

    if (tracker->root == NULL) {
        printf("| %-51s |\n", "No credit card payments recorded yet.");
    } else {
        printBstInOrder(tracker->root);
    }

    printf("+-----------------------+--------------+--------------+\n");
    printf("Card Revenue : $%.2f (%d tx)\n", tracker->cardTotal, tracker->cardTxCount);
    printf("Cash Revenue : $%.2f (%d tx)\n", tracker->cashTotal, tracker->cashTxCount);
    printf("Total Revenue: $%.2f\n", tracker->cardTotal + tracker->cashTotal);
    if (useColor) {
        printf("%s", UI_COLOR_RESET);
    }
}

static void freeBstNodes(PaymentNode *node) {
    if (node == NULL) {
        return;
    }
    freeBstNodes(node->left);
    freeBstNodes(node->right);
    free(node);
}

void paymentFree(PaymentTracker *tracker) {
    if (tracker == NULL) {
        return;
    }
    freeBstNodes(tracker->root);
    tracker->root = NULL;
    tracker->cardTotal = 0.0;
    tracker->cardTxCount = 0;
    tracker->cashTotal = 0.0;
    tracker->cashTxCount = 0;
}
