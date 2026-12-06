#include "order_queue.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>

void queueInit(OrderQueue *queue) {
    if (queue == NULL) {
        return;
    }
    queue->front = NULL;
    queue->rear = NULL;
    queue->nextOrderId = 1;
    queue->count = 0;
}

bool queueEnqueue(OrderQueue *queue, int tableNo, int foodNo,
                  const char *foodName, double unitPrice, int quantity) {
    if (queue == NULL || foodName == NULL || tableNo <= 0 || quantity <= 0 || unitPrice < 0.0) {
        return false;
    }

    OrderNode *node = (OrderNode *)malloc(sizeof(OrderNode));
    if (node == NULL) {
        return false;
    }

    node->orderId = queue->nextOrderId++;
    node->tableNo = tableNo;
    node->foodNo = foodNo;
    snprintf(node->foodName, sizeof(node->foodName), "%s", foodName);
    node->unitPrice = unitPrice;
    node->quantity = quantity;
    node->next = NULL;

    if (queue->rear == NULL) {
        queue->front = node;
        queue->rear = node;
    } else {
        queue->rear->next = node;
        queue->rear = node;
    }

    queue->count++;
    return true;
}

bool queueDequeue(OrderQueue *queue, OrderNode *outOrder) {
    if (queue == NULL || queue->front == NULL) {
        return false;
    }

    OrderNode *temp = queue->front;
    if (outOrder != NULL) {
        *outOrder = *temp;
        outOrder->next = NULL;
    }

    queue->front = temp->next;
    if (queue->front == NULL) {
        queue->rear = NULL;
    }

    free(temp);
    queue->count--;
    return true;
}

const OrderNode *queuePeek(const OrderQueue *queue) {
    if (queue == NULL) {
        return NULL;
    }
    return queue->front;
}

void queuePrint(const OrderQueue *queue, bool useColor) {
    if (queue == NULL || queue->front == NULL) {
        printf("\nKitchen order queue is empty.\n");
        return;
    }

    if (useColor) {
        printf("%s", UI_COLOR_CYAN);
    }
    printf("\nPending Kitchen Queue (%zu item(s)):\n", queue->count);
    printf("+----------+----------+----------------------+----------+------------+\n");
    printf("| %-8s | %-8s | %-20s | %-8s | %-10s |\n",
           "Order ID", "Table", "Food Name", "Quantity", "Subtotal");
    printf("+----------+----------+----------------------+----------+------------+\n");

    const OrderNode *curr = queue->front;
    while (curr != NULL) {
        printf("| %-8d | %-8d | %-20s | %-8d | %10.2f |\n",
               curr->orderId, curr->tableNo, curr->foodName,
               curr->quantity, curr->unitPrice * curr->quantity);
        curr = curr->next;
    }

    printf("+----------+----------+----------------------+----------+------------+\n");
    if (useColor) {
        printf("%s", UI_COLOR_RESET);
    }
}

void queueFree(OrderQueue *queue) {
    if (queue == NULL) {
        return;
    }

    OrderNode *curr = queue->front;
    while (curr != NULL) {
        OrderNode *next = curr->next;
        free(curr);
        curr = next;
    }
    queue->front = NULL;
    queue->rear = NULL;
    queue->count = 0;
}

void ledgerInit(OrderLedger *ledger) {
    if (ledger == NULL) {
        return;
    }
    ledger->head = NULL;
    ledger->tail = NULL;
    ledger->count = 0;
}

bool ledgerRecord(OrderLedger *ledger, int orderId, int tableNo, int foodNo,
                  const char *foodName, double unitPrice, int quantity) {
    if (ledger == NULL || foodName == NULL || tableNo <= 0 || quantity <= 0) {
        return false;
    }

    OrderNode *node = (OrderNode *)malloc(sizeof(OrderNode));
    if (node == NULL) {
        return false;
    }

    node->orderId = orderId;
    node->tableNo = tableNo;
    node->foodNo = foodNo;
    snprintf(node->foodName, sizeof(node->foodName), "%s", foodName);
    node->unitPrice = unitPrice;
    node->quantity = quantity;
    node->next = NULL;

    if (ledger->tail == NULL) {
        ledger->head = node;
        ledger->tail = node;
    } else {
        ledger->tail->next = node;
        ledger->tail = node;
    }

    ledger->count++;
    return true;
}

double ledgerTableTotal(const OrderLedger *ledger, int tableNo) {
    if (ledger == NULL) {
        return 0.0;
    }

    double total = 0.0;
    const OrderNode *curr = ledger->head;
    while (curr != NULL) {
        if (curr->tableNo == tableNo) {
            total += curr->unitPrice * curr->quantity;
        }
        curr = curr->next;
    }
    return total;
}

void ledgerPrintTableBill(const OrderLedger *ledger, int tableNo, bool useColor) {
    if (ledger == NULL) {
        return;
    }

    double total = 0.0;
    bool hasItems = false;

    if (useColor) {
        printf("%s", UI_COLOR_YELLOW);
    }
    printf("\nBill for Table %d:\n", tableNo);
    printf("+----------------------+----------+------------+------------+\n");
    printf("| %-20s | %-8s | %-10s | %-10s |\n",
           "Food Name", "Quantity", "Unit ($)", "Total ($)");
    printf("+----------------------+----------+------------+------------+\n");

    const OrderNode *curr = ledger->head;
    while (curr != NULL) {
        if (curr->tableNo == tableNo) {
            double lineTotal = curr->unitPrice * curr->quantity;
            printf("| %-20s | %-8d | %10.2f | %10.2f |\n",
                   curr->foodName, curr->quantity, curr->unitPrice, lineTotal);
            total += lineTotal;
            hasItems = true;
        }
        curr = curr->next;
    }

    if (!hasItems) {
        printf("| %-55s |\n", "No orders recorded for this table.");
    }
    printf("+----------------------+----------+------------+------------+\n");
    printf("Total Amount: $%.2f\n", total);
    if (useColor) {
        printf("%s", UI_COLOR_RESET);
    }
}

void ledgerFree(OrderLedger *ledger) {
    if (ledger == NULL) {
        return;
    }

    OrderNode *curr = ledger->head;
    while (curr != NULL) {
        OrderNode *next = curr->next;
        free(curr);
        curr = next;
    }
    ledger->head = NULL;
    ledger->tail = NULL;
    ledger->count = 0;
}
