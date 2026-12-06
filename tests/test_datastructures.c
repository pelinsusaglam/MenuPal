#include "menu.h"
#include "nav_stack.h"
#include "order_queue.h"
#include "payment_bst.h"
#include "ui.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static bool approxEqual(double a, double b) {
    return fabs(a - b) < 1e-6;
}

static void testMenuLinkedList(void) {
    MenuList menu;
    menuInit(&menu);
    assert(menu.count == 0);
    assert(menu.head == NULL);

    int id1 = menuAddFood(&menu, "Classic Burger", 7.50, 10);
    int id2 = menuAddFood(&menu, "Cheeseburger", 8.50, 15);
    int id3 = menuAddFood(&menu, "Caesar Salad", 6.25, 8);
    assert(id1 == 1 && id2 == 2 && id3 == 3);
    assert(menu.count == 3);

    /* Invalid additions should be rejected */
    assert(menuAddFood(&menu, "", 5.0, 1) == -1);
    assert(menuAddFood(&menu, "Freebie", -1.0, 1) == -1);
    assert(menuAddFood(&menu, "NegStock", 1.0, -5) == -1);
    assert(menu.count == 3);

    /* Removing middle item keeps remaining IDs stable */
    assert(menuRemoveFood(&menu, id2) == true);
    assert(menuRemoveFood(&menu, 999) == false);
    assert(menu.count == 2);
    assert(menuFindById(&menu, id2) == NULL);
    assert(menuFindById(&menu, id3) != NULL);
    assert(menuFindById(&menu, id3)->foodNo == 3);

    /* Case-insensitive substring search */
    const Food *results[8];
    size_t matches = menuSearchByName(&menu, "burger", results, 8);
    assert(matches == 1);
    assert(strcmp(results[0]->name, "Classic Burger") == 0);

    matches = menuSearchByName(&menu, "SALAD", results, 8);
    assert(matches == 1);
    assert(results[0]->foodNo == id3);

    menuFree(&menu);
    assert(menu.head == NULL);
    assert(menu.count == 0);
    printf("  [PASS] Menu Linked List\n");
}

static void testOrderQueueAndLedger(void) {
    OrderQueue queue;
    OrderLedger ledger;
    queueInit(&queue);
    ledgerInit(&ledger);

    assert(queuePeek(&queue) == NULL);
    OrderNode out;
    assert(queueDequeue(&queue, &out) == false);

    assert(queueEnqueue(&queue, 4, 1, "Burger", 6.99, 2) == true);
    assert(queueEnqueue(&queue, 4, 7, "French Fries", 3.49, 1) == true);
    assert(queueEnqueue(&queue, 2, 10, "Soda", 2.49, 3) == true);
    assert(queue.count == 3);

    assert(ledgerRecord(&ledger, 1, 4, 1, "Burger", 6.99, 2) == true);
    assert(ledgerRecord(&ledger, 2, 4, 7, "French Fries", 3.49, 1) == true);
    assert(ledgerRecord(&ledger, 3, 2, 10, "Soda", 2.49, 3) == true);

    /* FIFO order check */
    assert(queuePeek(&queue)->orderId == 1);
    assert(queueDequeue(&queue, &out) == true);
    assert(out.orderId == 1 && out.tableNo == 4 && out.quantity == 2);
    assert(queueDequeue(&queue, &out) == true);
    assert(out.orderId == 2 && strcmp(out.foodName, "French Fries") == 0);
    assert(queueDequeue(&queue, &out) == true);
    assert(out.orderId == 3 && out.tableNo == 2);

    /* Rear pointer must reset to NULL once queue empties */
    assert(queue.front == NULL && queue.rear == NULL && queue.count == 0);
    assert(queueDequeue(&queue, &out) == false);

    /* Can enqueue again after emptying */
    assert(queueEnqueue(&queue, 5, 1, "Burger", 6.99, 1) == true);
    assert(queue.count == 1 && queue.front == queue.rear);

    /* Ledger retains table bills even after kitchen serves orders */
    assert(approxEqual(ledgerTableTotal(&ledger, 4), 2 * 6.99 + 3.49));
    assert(approxEqual(ledgerTableTotal(&ledger, 2), 3 * 2.49));
    assert(approxEqual(ledgerTableTotal(&ledger, 99), 0.0));

    queueFree(&queue);
    ledgerFree(&ledger);
    printf("  [PASS] Order Queue & Billing Ledger\n");
}

static void testNavStack(void) {
    NavStack stack;
    stackInit(&stack);
    assert(stackIsEmpty(&stack) == true);

    NavScreen screen;
    assert(stackPop(&stack, &screen) == false);
    assert(stackPeek(&stack, &screen) == false);

    assert(stackPush(&stack, NAV_HOME) == true);
    assert(stackPush(&stack, NAV_CUSTOMER) == true);
    assert(stack.depth == 2);

    assert(stackPeek(&stack, &screen) == true);
    assert(screen == NAV_CUSTOMER);

    assert(stackPop(&stack, &screen) == true);
    assert(screen == NAV_CUSTOMER);
    assert(stackPop(&stack, &screen) == true);
    assert(screen == NAV_HOME);
    assert(stackIsEmpty(&stack) == true);

    stackFree(&stack);
    printf("  [PASS] Navigation Stack\n");
}

static void testPaymentBst(void) {
    PaymentTracker tracker;
    paymentInit(&tracker);

    /* Reject malformed card numbers */
    assert(paymentRecordCard(&tracker, "1234", 10.0) == false);
    assert(paymentRecordCard(&tracker, "4111-abcd-1111-1111", 10.0) == false);
    assert(paymentRecordCard(&tracker, "4111-1111-1111-1111", -5.0) == false);

    /* Record distinct and duplicate cards (with formatting variations) */
    assert(paymentRecordCard(&tracker, "4111 1111 1111 1111", 20.00) == true);
    assert(paymentRecordCard(&tracker, "5500-0000-0000-0004", 15.50) == true);
    assert(paymentRecordCard(&tracker, "4111-1111-1111-1111", 10.25) == true);
    paymentRecordCash(&tracker, 7.50);

    const PaymentNode *visa = paymentFindCard(&tracker, "4111111111111111");
    assert(visa != NULL);
    assert(visa->txCount == 2);
    assert(approxEqual(visa->totalAmount, 30.25));

    const PaymentNode *mc = paymentFindCard(&tracker, "5500000000000004");
    assert(mc != NULL);
    assert(mc->txCount == 1);
    assert(approxEqual(mc->totalAmount, 15.50));

    assert(approxEqual(tracker.cardTotal, 45.75));
    assert(tracker.cardTxCount == 3);
    assert(approxEqual(tracker.cashTotal, 7.50));
    assert(tracker.cashTxCount == 1);

    char masked[32];
    paymentMaskCard("4111111111111111", masked, sizeof(masked));
    assert(strcmp(masked, "****-****-****-1111") == 0);

    paymentFree(&tracker);
    assert(tracker.root == NULL);
    printf("  [PASS] Payment Binary Search Tree\n");
}

int main(void) {
    printf("Running MenuPal data structure unit tests...\n");
    testMenuLinkedList();
    testOrderQueueAndLedger();
    testNavStack();
    testPaymentBst();
    printf("All unit tests passed!\n");
    return 0;
}
