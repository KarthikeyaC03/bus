/**
 * booking.c
 * ─────────────────────────────────────────────────────────────────────────
 * Passenger booking, waiting-list management, and ticket cancellation.
 *
 * Booking Algorithm:
 *   1. Collect passenger details + category (emergency / senior / etc.)
 *   2. If seats available  → assign next free seat immediately.
 *   3. If seats full       → enqueue passenger in bus's PassengerPQ
 *                            (max-heap: highest priority waits at front).
 *
 * Cancellation Algorithm:
 *   1. Locate booking by reference or passenger ID.
 *   2. Free the seat in seat_map[].
 *   3. Record cancellation in the linked-list cancel_history.
 *   4. Peek at bus's waiting_list PQ:
 *        - If non-empty, dequeue highest-priority passenger
 *          and assign them the freed seat automatically.
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/* ─── Label helpers ──────────────────────────────────────── */
const char *priorityLabel(PassengerPriority p) {
    switch (p) {
        case PRIORITY_EMERGENCY:   return "Emergency";
        case PRIORITY_SENIOR:      return "Senior Citizen";
        case PRIORITY_WOMEN_CHILD: return "Women/Child";
        case PRIORITY_REGULAR:     return "Regular";
        default:                   return "Unknown";
    }
}

/**
 * assignSeat
 * Finds the first free seat in the bus's seat_map.
 * Returns seat number (1-based), or 0 if full.
 * Time: O(n) where n = total_seats
 */
static int assignSeat(Bus *b, int passenger_id) {
    for (int s = 1; s <= b->total_seats; s++) {
        if (b->seat_map[s] == 0) {
            b->seat_map[s] = passenger_id;
            b->available_seats--;
            return s;
        }
    }
    return 0; /* no free seat */
}

/**
 * freeSeat
 * Marks seat as vacant and increments available_seats.
 */
static void freeSeat(Bus *b, int seat_number) {
    if (seat_number < 1 || seat_number > b->total_seats) return;
    if (b->seat_map[seat_number] != 0) {
        b->seat_map[seat_number] = 0;
        b->available_seats++;
    }
}

/**
 * bookTicket
 * Full interactive booking flow.
 * Returns index into ctx->bookings[] or -1 on failure.
 */
int bookTicket(SystemContext *ctx) {
    printHeader("BOOK TICKET");

    if (ctx->bus_count == 0) {
        printf("  [ERROR] No buses registered.\n");
        return -1;
    }

    displayBuses(ctx);

    int bus_id = getIntInput("\n  Enter Bus ID to book: ", 1, 9999);
    int bidx   = findBusById(ctx, bus_id);
    if (bidx < 0) {
        printf("  [ERROR] Bus ID %d not found.\n", bus_id);
        return -1;
    }

    Bus *b = &ctx->buses[bidx];
    if (b->status == BUS_CANCELLED) {
        printf("  [ERROR] This bus has been cancelled.\n");
        return -1;
    }

    /* Collect passenger info */
    Passenger p;
    memset(&p, 0, sizeof(Passenger));
    p.passenger_id  = ctx->next_passenger_id++;
    p.bus_id        = bus_id;
    p.booking_time  = time(NULL);

    getStringInput("\n  Passenger Name : ", p.name, MAX_NAME_LEN);
    p.age = getIntInput("  Age            : ", 1, 120);

    /* Auto-categorise or manual */
    printf("\n  Select Passenger Category:\n");
    printf("    1. Emergency (medical / critical)\n");
    printf("    2. Senior Citizen (60+)\n");
    printf("    3. Women / Child (below 12)\n");
    printf("    4. Regular\n");

    /* Smart suggestion based on age */
    if (p.age >= 60)
        printf("  [Suggested: Senior Citizen based on age %d]\n", p.age);
    else if (p.age < 12)
        printf("  [Suggested: Women/Child based on age %d]\n", p.age);

    int cat = getIntInput("  Choice (1-4)   : ", 1, 4);
    switch (cat) {
        case 1: p.priority = PRIORITY_EMERGENCY;   break;
        case 2: p.priority = PRIORITY_SENIOR;      break;
        case 3: p.priority = PRIORITY_WOMEN_CHILD; break;
        default:p.priority = PRIORITY_REGULAR;     break;
    }

    int serial = ctx->next_booking_serial++;
    generateBookingRef(p.booking_ref, p.passenger_id, bus_id);

    /* ── Core booking logic ── */
    if (b->available_seats > 0) {
        /* Direct seat assignment */
        p.seat_number = assignSeat(b, p.passenger_id);
        p.is_waiting  = 0;

        printf("\n  ╔══════════════════════════════════════╗\n");
        printf("  ║         BOOKING CONFIRMED            ║\n");
        printf("  ╠══════════════════════════════════════╣\n");
        printf("  ║ Ref     : %-27s║\n", p.booking_ref);
        printf("  ║ Name    : %-27s║\n", p.name);
        printf("  ║ Bus     : %-27s║\n", b->bus_number);
        printf("  ║ Route   : %-27s║\n", b->route_name);
        printf("  ║ Seat    : %-27d║\n", p.seat_number);
        printf("  ║ Priority: %-27s║\n", priorityLabel(p.priority));
        printf("  ╚══════════════════════════════════════╝\n");
    } else {
        /* No seats – add to priority waiting list */
        p.seat_number = 0;
        p.is_waiting  = 1;

        int ok = pq_passenger_enqueue(&b->waiting_list, p, serial);
        if (!ok) {
            printf("  [ERROR] Waiting list also full for this bus.\n");
            return -1;
        }

        printf("\n  ⚠  No seats available. Added to PRIORITY WAITING LIST.\n");
        printf("  ┌─────────────────────────────────────┐\n");
        printf("  │ Ref     : %-26s│\n", p.booking_ref);
        printf("  │ Name    : %-26s│\n", p.name);
        printf("  │ Priority: %-26s│\n", priorityLabel(p.priority));
        printf("  │ Position: %-26d│\n", b->waiting_list.size);
        printf("  └─────────────────────────────────────┘\n");
        printf("  You will be notified when a seat is freed.\n");
    }

    /* Store booking in global bookings array */
    if (ctx->booking_count < MAX_BUSES * MAX_SEATS) {
        ctx->bookings[ctx->booking_count++] = p;
    }

    saveBookings(ctx);
    return ctx->booking_count - 1;
}

/**
 * cancelTicket
 * Cancels a booking by reference, frees the seat,
 * and promotes the top-waiting passenger (if any).
 */
int cancelTicket(SystemContext *ctx) {
    printHeader("CANCEL TICKET");

    char ref[16];
    getStringInput("  Enter Booking Reference: ", ref, 16);

    /* Find booking */
    int found = -1;
    for (int i = 0; i < ctx->booking_count; i++) {
        if (strcmp(ctx->bookings[i].booking_ref, ref) == 0) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        printf("  [ERROR] Booking reference '%s' not found.\n", ref);
        return -1;
    }

    Passenger *p = &ctx->bookings[found];
    if (p->seat_number == 0 && p->is_waiting) {
        /* Remove from waiting list PQ */
        int bidx = findBusById(ctx, p->bus_id);
        if (bidx >= 0)
            pq_passenger_remove_by_id(&ctx->buses[bidx].waiting_list, p->passenger_id);
        printf("  [OK] Removed from waiting list. Ref: %s\n", ref);
    } else {
        int bidx = findBusById(ctx, p->bus_id);
        if (bidx < 0) {
            printf("  [ERROR] Associated bus not found.\n");
            return -1;
        }
        Bus *b = &ctx->buses[bidx];
        int freed_seat = p->seat_number;

        /* Record in cancellation linked list */
        cancel_list_add(&ctx->cancel_history, p, freed_seat);

        /* Free the seat */
        freeSeat(b, freed_seat);

        printf("  [OK] Seat %d on bus %s freed.\n", freed_seat, b->bus_number);

        /* ── Promote from waiting list ── */
        Passenger promoted;
        if (pq_passenger_dequeue(&b->waiting_list, &promoted)) {
            promoted.seat_number = assignSeat(b, promoted.passenger_id);
            promoted.is_waiting  = 0;

            /* Update the booking record */
            for (int i = 0; i < ctx->booking_count; i++) {
                if (ctx->bookings[i].passenger_id == promoted.passenger_id) {
                    ctx->bookings[i].seat_number = promoted.seat_number;
                    ctx->bookings[i].is_waiting  = 0;
                    break;
                }
            }

            printf("\n  ★ SEAT AUTO-ASSIGNED FROM WAITING LIST:\n");
            printf("    Name    : %s\n", promoted.name);
            printf("    Priority: %s\n", priorityLabel(promoted.priority));
            printf("    New Seat: %d\n", promoted.seat_number);
            printf("    Ref     : %s\n", promoted.booking_ref);
        } else {
            printf("  (No waiting passengers to promote.)\n");
        }
    }

    /* Mark booking as cancelled (seat = -1 signals cancelled) */
    p->seat_number = -1;
    p->is_waiting  = 0;

    saveBookings(ctx);
    saveBuses(ctx);
    return 0;
}

/**
 * displayPassengerBookings
 * Shows all confirmed bookings for a given bus.
 */
void displayPassengerBookings(const SystemContext *ctx, int bus_id) {
    int bidx = findBusById(ctx, bus_id);
    if (bidx < 0) {
        printf("  [ERROR] Bus ID %d not found.\n", bus_id);
        return;
    }
    const Bus *b = &ctx->buses[bidx];

    printHeader("PASSENGER BOOKINGS");
    printf("  Bus: %s  |  Route: %s\n\n", b->bus_number, b->route_name);

    printf("  %-5s %-20s %-6s %-20s %-8s %-14s\n",
           "Seat", "Name", "Age", "Priority", "Ref", "Status");
    printSeparator('-', 80);

    int shown = 0;
    for (int i = 0; i < ctx->booking_count; i++) {
        const Passenger *p = &ctx->bookings[i];
        if (p->bus_id != bus_id || p->seat_number <= 0) continue;
        printf("  %-5d %-20s %-6d %-20s %-8s %-14s\n",
               p->seat_number, p->name, p->age,
               priorityLabel(p->priority),
               p->booking_ref,
               p->is_waiting ? "Waiting" : "Confirmed");
        shown++;
    }
    if (shown == 0)
        printf("  No confirmed bookings.\n");

    if (b->waiting_list.size > 0) {
        printf("\n  --- Waiting List (Priority Queue) ---\n");
        pq_passenger_display(&b->waiting_list);
    }
}

/**
 * saveBookings / loadBookings
 * Binary serialisation of all Passenger records.
 */
void saveBookings(const SystemContext *ctx) {
    FILE *fp = fopen(BOOKING_FILE, "wb");
    if (!fp) return;
    fwrite(&ctx->booking_count,          sizeof(int), 1, fp);
    fwrite(&ctx->next_passenger_id,      sizeof(int), 1, fp);
    fwrite(&ctx->next_booking_serial,    sizeof(int), 1, fp);
    fwrite(ctx->bookings, sizeof(Passenger), ctx->booking_count, fp);
    fclose(fp);
}

void loadBookings(SystemContext *ctx) {
    FILE *fp = fopen(BOOKING_FILE, "rb");
    if (!fp) return;
    fread(&ctx->booking_count,       sizeof(int), 1, fp);
    fread(&ctx->next_passenger_id,   sizeof(int), 1, fp);
    fread(&ctx->next_booking_serial, sizeof(int), 1, fp);
    if (ctx->booking_count > MAX_BUSES * MAX_SEATS)
        ctx->booking_count = MAX_BUSES * MAX_SEATS;
    fread(ctx->bookings, sizeof(Passenger), ctx->booking_count, fp);
    fclose(fp);
    printf("  [INFO] Loaded %d booking(s) from '%s'.\n", ctx->booking_count, BOOKING_FILE);
}
