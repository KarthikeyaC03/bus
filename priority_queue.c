/**
 * priority_queue.c
 * ─────────────────────────────────────────────────────────────────────────
 * Two priority queues implemented from scratch using binary heaps:
 *
 *  1. PassengerPQ  → Max-Heap
 *     Key = priority_level * 1000 + (MAX_INT - booking_serial)
 *     Higher priority passengers float to the top.
 *     Tie-break: earlier booking time wins (FIFO within same priority).
 *
 *  2. BusArrivalPQ → Min-Heap
 *     Key = effective_eta (eta_minutes + delay_minutes)
 *     Bus arriving soonest is always at root.
 *
 * Time Complexities:
 *   - enqueue  : O(log n)   — bubble-up after insertion at tail
 *   - dequeue  : O(log n)   — replace root with tail, sift-down
 *   - peek     : O(1)       — root is always extreme element
 *   - build    : O(n)       — done via repeated enqueue → O(n log n)
 *                             (Floyd's heapify is O(n) but not needed here)
 * Space: O(n) — static array heap, no dynamic allocation
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/* ═══════════════════════════════════════════════════════════
 * SECTION 1: PASSENGER PRIORITY QUEUE (MAX-HEAP)
 * ═══════════════════════════════════════════════════════════ */

/* Heap index helpers (1-based indexing for clarity) */
static int pq_parent(int i)       { return i / 2; }
static int pq_left_child(int i)   { return 2 * i; }
static int pq_right_child(int i)  { return 2 * i + 1; }

/**
 * pq_passenger_init
 * Initialises an empty passenger priority queue.
 */
void pq_passenger_init(PassengerPQ *pq) {
    pq->size = 0;
    memset(pq->data, 0, sizeof(pq->data));
}

/**
 * pq_swap_passenger
 * Swaps two heap nodes in place.
 */
static void pq_swap_passenger(PassengerHeapNode *a, PassengerHeapNode *b) {
    PassengerHeapNode tmp = *a;
    *a = *b;
    *b = tmp;
}

/**
 * pq_bubble_up (Max-Heap)
 * After inserting at tail, moves node upward while its key
 * is greater than its parent's key.
 * Time: O(log n)
 */
static void pq_bubble_up(PassengerPQ *pq, int i) {
    while (i > 1 && pq->data[i].heap_key > pq->data[pq_parent(i)].heap_key) {
        pq_swap_passenger(&pq->data[i], &pq->data[pq_parent(i)]);
        i = pq_parent(i);
    }
}

/**
 * pq_sift_down (Max-Heap)
 * After removing root, places last element at root and pushes
 * it downward to restore heap property.
 * Time: O(log n)
 */
static void pq_sift_down_passenger(PassengerPQ *pq, int i) {
    int largest = i;
    int l = pq_left_child(i);
    int r = pq_right_child(i);

    if (l <= pq->size && pq->data[l].heap_key > pq->data[largest].heap_key)
        largest = l;
    if (r <= pq->size && pq->data[r].heap_key > pq->data[largest].heap_key)
        largest = r;

    if (largest != i) {
        pq_swap_passenger(&pq->data[i], &pq->data[largest]);
        pq_sift_down_passenger(pq, largest);
    }
}

/**
 * pq_passenger_enqueue
 * Adds a passenger to the priority queue.
 * heap_key = priority_level * 1000 + (10000 - serial)
 *   → higher priority level wins; within same level, earlier booking wins.
 * Returns 1 on success, 0 if queue is full.
 */
int pq_passenger_enqueue(PassengerPQ *pq, Passenger p, int serial) {
    if (pq->size >= MAX_WAITING) {
        printf("  [PQ] Waiting list is full (capacity: %d).\n", MAX_WAITING);
        return 0;
    }
    pq->size++;
    pq->data[pq->size].passenger = p;
    /* Key formula: ensures higher priority floats up; FIFO within same level */
    pq->data[pq->size].heap_key  = (int)p.priority * 10000 + (99999 - serial);
    pq_bubble_up(pq, pq->size);
    return 1;
}

/**
 * pq_passenger_dequeue
 * Removes and returns the highest-priority passenger.
 * Returns 1 on success, 0 if empty.
 */
int pq_passenger_dequeue(PassengerPQ *pq, Passenger *out) {
    if (pq->size == 0) return 0;
    *out = pq->data[1].passenger;
    pq->data[1] = pq->data[pq->size];
    pq->size--;
    if (pq->size > 0)
        pq_sift_down_passenger(pq, 1);
    return 1;
}

/**
 * pq_passenger_peek
 * Returns highest-priority passenger without removing.
 */
int pq_passenger_peek(const PassengerPQ *pq, Passenger *out) {
    if (pq->size == 0) return 0;
    *out = pq->data[1].passenger;
    return 1;
}

/**
 * pq_passenger_remove_by_id
 * Finds a specific passenger (by ID) and removes from heap.
 * Uses linear search + re-heapify. Time: O(n log n) worst case.
 */
int pq_passenger_remove_by_id(PassengerPQ *pq, int passenger_id) {
    int found = -1;
    for (int i = 1; i <= pq->size; i++) {
        if (pq->data[i].passenger.passenger_id == passenger_id) {
            found = i;
            break;
        }
    }
    if (found == -1) return 0;

    /* Replace with last element and re-heapify */
    pq->data[found] = pq->data[pq->size];
    pq->size--;
    if (found <= pq->size) {
        pq_bubble_up(pq, found);
        pq_sift_down_passenger(pq, found);
    }
    return 1;
}

/**
 * pq_passenger_display
 * Prints all waiting passengers in heap order (not sorted).
 * A full heap-sort would be O(n log n); we just display stored order.
 */
void pq_passenger_display(const PassengerPQ *pq) {
    if (pq->size == 0) {
        printf("  (Waiting list is empty)\n");
        return;
    }
    printf("  %-5s %-20s %-6s %-20s %-10s\n",
           "Pos", "Name", "Age", "Priority", "Booking Ref");
    printSeparator('-', 70);
    for (int i = 1; i <= pq->size; i++) {
        const Passenger *p = &pq->data[i].passenger;
        printf("  %-5d %-20s %-6d %-20s %-10s\n",
               i, p->name, p->age,
               priorityLabel(p->priority),
               p->booking_ref);
    }
}


/* ═══════════════════════════════════════════════════════════
 * SECTION 2: BUS ARRIVAL PRIORITY QUEUE (MIN-HEAP)
 * ═══════════════════════════════════════════════════════════ */

/**
 * pq_swap_arrival
 */
static void pq_swap_arrival(BusArrivalNode *a, BusArrivalNode *b) {
    BusArrivalNode tmp = *a;
    *a = *b;
    *b = tmp;
}

/**
 * pq_bubble_up_arrival (Min-Heap)
 * Smallest effective_eta floats to root.
 */
static void pq_bubble_up_arrival(BusArrivalPQ *pq, int i) {
    while (i > 1 && pq->data[i].effective_eta < pq->data[pq_parent(i)].effective_eta) {
        pq_swap_arrival(&pq->data[i], &pq->data[pq_parent(i)]);
        i = pq_parent(i);
    }
}

/**
 * pq_sift_down_arrival (Min-Heap)
 */
static void pq_sift_down_arrival(BusArrivalPQ *pq, int i) {
    int smallest = i;
    int l = pq_left_child(i);
    int r = pq_right_child(i);

    if (l <= pq->size && pq->data[l].effective_eta < pq->data[smallest].effective_eta)
        smallest = l;
    if (r <= pq->size && pq->data[r].effective_eta < pq->data[smallest].effective_eta)
        smallest = r;

    if (smallest != i) {
        pq_swap_arrival(&pq->data[i], &pq->data[smallest]);
        pq_sift_down_arrival(pq, smallest);
    }
}

/**
 * pq_arrival_init
 */
void pq_arrival_init(BusArrivalPQ *pq) {
    pq->size = 0;
}

/**
 * pq_arrival_enqueue
 * Returns 1 on success, 0 if full.
 */
int pq_arrival_enqueue(BusArrivalPQ *pq, BusArrivalNode node) {
    if (pq->size >= MAX_BUSES) return 0;
    pq->size++;
    pq->data[pq->size] = node;
    pq_bubble_up_arrival(pq, pq->size);
    return 1;
}

/**
 * pq_arrival_dequeue
 * Returns bus with lowest effective ETA.
 */
int pq_arrival_dequeue(BusArrivalPQ *pq, BusArrivalNode *out) {
    if (pq->size == 0) return 0;
    *out = pq->data[1];
    pq->data[1] = pq->data[pq->size];
    pq->size--;
    if (pq->size > 0)
        pq_sift_down_arrival(pq, 1);
    return 1;
}

/**
 * pq_arrival_peek
 */
int pq_arrival_peek(const BusArrivalPQ *pq, BusArrivalNode *out) {
    if (pq->size == 0) return 0;
    *out = pq->data[1];
    return 1;
}

/**
 * pq_arrival_rebuild
 * Rebuilds the arrival PQ from scratch based on distances to ref_stop.
 * Called whenever bus positions are updated.
 * Time: O(n log n)
 */
void pq_arrival_rebuild(SystemContext *ctx, GpsCoord ref_stop) {
    pq_arrival_init(&ctx->arrival_pq);
    for (int i = 0; i < ctx->bus_count; i++) {
        Bus *b = &ctx->buses[i];
        if (b->status == BUS_CANCELLED || b->status == BUS_ARRIVED)
            continue;

        double dist = calculateDistance(b->current_position, ref_stop);
        int eta = (b->speed_kmh > 0.1)
                  ? (int)((dist / b->speed_kmh) * 60.0)
                  : 999;

        BusArrivalNode node;
        node.bus_id       = b->bus_id;
        node.distance_km  = dist;
        node.eta_minutes  = eta;
        node.delay_minutes = (b->status == BUS_DELAYED) ? 10 : 0;
        node.effective_eta = eta + node.delay_minutes;

        pq_arrival_enqueue(&ctx->arrival_pq, node);
    }
}

/**
 * pq_arrival_display
 * Prints all buses in the arrival PQ from closest to farthest.
 * We use a temporary copy to avoid destroying the PQ.
 */
void pq_arrival_display(const BusArrivalPQ *pq, const SystemContext *ctx) {
    if (pq->size == 0) {
        printf("  No buses in tracking queue.\n");
        return;
    }
    /* Work on a copy to preserve the original heap */
    BusArrivalPQ copy = *pq;

    printf("\n  %-5s %-12s %-20s %-12s %-10s %-10s\n",
           "Rank", "Bus ID", "Bus Number", "Distance(km)", "ETA(min)", "Status");
    printSeparator('-', 76);

    int rank = 1;
    BusArrivalNode node;
    while (pq_arrival_dequeue(&copy, &node)) {
        int idx = findBusById(ctx, node.bus_id);
        const char *bnum = (idx >= 0) ? ctx->buses[idx].bus_number : "???";
        const char *stat = (node.delay_minutes > 0) ? "DELAYED" : "ON TIME";
        printf("  %-5d %-12d %-20s %-12.2f %-10d %-10s\n",
               rank++, node.bus_id, bnum,
               node.distance_km, node.effective_eta, stat);
    }
}
