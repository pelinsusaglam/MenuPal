#ifndef MENUPAL_PAYMENT_BST_H
#define MENUPAL_PAYMENT_BST_H

#include <stdbool.h>
#include <stddef.h>

#define PAYMENT_CARD_MAX 24

typedef struct PaymentNode {
    char creditCardNumber[PAYMENT_CARD_MAX];
    double totalAmount;
    int txCount;
    struct PaymentNode *left;
    struct PaymentNode *right;
} PaymentNode;

typedef struct {
    PaymentNode *root;
    double cardTotal;
    int cardTxCount;
    double cashTotal;
    int cashTxCount;
} PaymentTracker;

/** Initializes an empty payment tracker and BST. */
void paymentInit(PaymentTracker *tracker);

/** Validates and normalizes a card string (12-19 digits, spaces/hyphens allowed). */
bool paymentNormalizeCard(const char *rawInput, char *normalizedOut, size_t outSize);

/** Formats a normalized card number as ****-****-****-1234 for display. */
void paymentMaskCard(const char *cardNumber, char *maskedOut, size_t outSize);

/**
 * Inserts or updates a credit card payment in the BST.
 * Duplicate card numbers accumulate totalAmount and txCount.
 */
bool paymentRecordCard(PaymentTracker *tracker, const char *rawCardNumber, double amount);

/** Records a cash payment in summary totals. */
void paymentRecordCash(PaymentTracker *tracker, double amount);

/** Searches the BST for a normalized card number. */
const PaymentNode *paymentFindCard(const PaymentTracker *tracker, const char *rawCardNumber);

/** Prints all card records in sorted order (in-order BST traversal) plus totals. */
void paymentPrintReport(const PaymentTracker *tracker, bool useColor);

/** Frees all nodes in the payment BST. */
void paymentFree(PaymentTracker *tracker);

#endif /* MENUPAL_PAYMENT_BST_H */
