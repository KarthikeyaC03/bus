/**
 * cancel_list.c
 * ─────────────────────────────────────────────────────────────────────────
 * Singly linked list for cancellation history.
 * Each cancelled booking is prepended to the list (O(1) insertion).
 *
 * Structure: CancelNode → CancelNode → ... → NULL
 * Memory is dynamically allocated per cancellation.
 * cancel_list_free() must be called at program exit to avoid leaks.
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/**
 * cancel_list_add
 * Prepends a new cancellation record to the head of the list.
 * Time: O(1)  Space: O(1) per call
 */
void cancel_list_add(CancelNode **head, const Passenger *p, int seat) {
    CancelNode *node = (CancelNode *)malloc(sizeof(CancelNode));
    if (!node) {
        fprintf(stderr, "  [ERROR] malloc failed in cancel_list_add.\n");
        return;
    }
    strncpy(node->booking_ref, p->booking_ref, 15);
    node->booking_ref[15] = '\0';
    node->passenger_id    = p->passenger_id;
    node->bus_id          = p->bus_id;
    node->seat_number     = seat;
    node->cancel_time     = time(NULL);
    node->next            = *head;
    *head                 = node;
}

/**
 * cancel_list_display
 * Traverses and prints all cancellation records.
 * Time: O(n)
 */
void cancel_list_display(const CancelNode *head) {
    printHeader("CANCELLATION HISTORY");
    if (!head) {
        printf("  No cancellations recorded.\n");
        return;
    }

    printf("  %-14s %-12s %-8s %-6s %-22s\n",
           "Ref", "Passenger ID", "Bus ID", "Seat", "Cancelled At");
    printSeparator('-', 70);

    const CancelNode *cur = head;
    int count = 0;
    while (cur) {
        char tbuf[22];
        struct tm *tm_info = localtime(&cur->cancel_time);
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", tm_info);

        printf("  %-14s %-12d %-8d %-6d %s\n",
               cur->booking_ref,
               cur->passenger_id,
               cur->bus_id,
               cur->seat_number,
               tbuf);
        cur = cur->next;
        count++;
    }
    printf("\n  Total cancellations: %d\n", count);
}

/**
 * cancel_list_free
 * Walks the list and frees all nodes.
 * Must be called before program exit.
 * Time: O(n)
 */
void cancel_list_free(CancelNode **head) {
    CancelNode *cur = *head;
    while (cur) {
        CancelNode *next = cur->next;
        free(cur);
        cur = next;
    }
    *head = NULL;
}
