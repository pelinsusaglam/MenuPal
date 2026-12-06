#ifndef MENUPAL_ORDER_QUEUE_H
#define MENUPAL_ORDER_QUEUE_H

#include "menu.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct OrderNode {
    int orderId;
    int tableNo;
    int foodNo;
    char foodName[MENU_NAME_MAX];
    double unitPrice;
    int quantity;
    struct OrderNode *next;
} OrderNode;

/** FIFO Queue for active kitchen orders. */
typedef struct {
    OrderNode *front;
    OrderNode *rear;
    int nextOrderId;
    size_t count;
} OrderQueue;

/** Singly linked ledger of all placed order items for table billing. */
typedef struct {
    OrderNode *head;
    OrderNode *tail;
    size_t count;
} OrderLedger;

/** Initializes an empty kitchen order queue. */
void queueInit(OrderQueue *queue);

/** Enqueues a new order item at the rear of the queue. */
bool queueEnqueue(OrderQueue *queue, int tableNo, int foodNo,
                  const char *foodName, double unitPrice, int quantity);

/**
 * Dequeues the oldest pending order from the front of the queue.
 * If outOrder is non-NULL, copies the dequeued order details into it.
 */
bool queueDequeue(OrderQueue *queue, OrderNode *outOrder);

/** Returns a read-only pointer to the front order without removing it. */
const OrderNode *queuePeek(const OrderQueue *queue);

/** Prints all pending kitchen orders in FIFO order. */
void queuePrint(const OrderQueue *queue, bool useColor);

/** Frees all nodes in the queue. */
void queueFree(OrderQueue *queue);

/** Initializes an empty billing ledger. */
void ledgerInit(OrderLedger *ledger);

/** Records a placed order line item in the billing ledger. */
bool ledgerRecord(OrderLedger *ledger, int orderId, int tableNo, int foodNo,
                  const char *foodName, double unitPrice, int quantity);

/** Computes the total bill for a specific table. */
double ledgerTableTotal(const OrderLedger *ledger, int tableNo);

/** Prints the itemized bill for a specific table. */
void ledgerPrintTableBill(const OrderLedger *ledger, int tableNo, bool useColor);

/** Frees all nodes in the billing ledger. */
void ledgerFree(OrderLedger *ledger);

#endif /* MENUPAL_ORDER_QUEUE_H */
