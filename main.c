/**
 * main.c
 * ─────────────────────────────────────────────────────────────────────────
 * Bus Tracking & Booking System
 * A University Data Structures Project
 *
 * Demonstrates:
 *   ✓ Priority Queue (Max-Heap)  – passenger booking priority
 *   ✓ Priority Queue (Min-Heap)  – bus arrival ordering
 *   ✓ Linked List                – cancellation history
 *   ✓ Struct arrays              – bus fleet & bookings
 *   ✓ File I/O                   – persistent data
 *   ✓ Haversine formula          – real GPS distance
 *   ✓ Simulation                 – bus movement over time
 *   ✓ Google Maps design         – API integration path
 *
 * Build: gcc -Wall -Wextra -o bus_system main.c bus_manager.c booking.c \
 *              tracking.c priority_queue.c cancel_list.c maps_sim.c utils.c \
 *              -lm
 *
 * Author  : University Data Structures Project
 * Language: C99
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/* Forward declaration of preloadSampleBuses from bus_manager.c */
void preloadSampleBuses(SystemContext *ctx);

/* ─── System initialisation ──────────────────────────────── */
static void system_init(SystemContext *ctx) {
    memset(ctx, 0, sizeof(SystemContext));
    ctx->next_passenger_id    = 1001;
    ctx->next_booking_serial  = 1;
    ctx->cancel_history       = NULL;
    pq_arrival_init(&ctx->arrival_pq);

    /* Load persisted data (if any) */
    loadBuses(ctx);
    loadBookings(ctx);

    /* If no buses exist (first run), seed with sample data */
    if (ctx->bus_count == 0) {
        printf("  [INFO] No existing data found. Loading sample buses...\n");
        preloadSampleBuses(ctx);
    }

    /* Rebuild arrival PQ from loaded bus positions */
    GpsCoord chennai_central = {13.0827, 80.2707};
    pq_arrival_rebuild(ctx, chennai_central);
}

/* ─── System cleanup ─────────────────────────────────────── */
static void system_cleanup(SystemContext *ctx) {
    saveBookings(ctx);
    saveBuses(ctx);
    cancel_list_free(&ctx->cancel_history);
    printf("\n  [INFO] All data saved. Goodbye!\n\n");
}

/* ─── Main menu display ──────────────────────────────────── */
static void print_menu(void) {
    printf("\n");
    printSeparator('=', 50);
    printf("  %-3s BUS TRACKING & BOOKING SYSTEM\n", "");
    printSeparator('-', 50);
    printf("   1. Add Bus\n");
    printf("   2. View All Buses\n");
    printf("   3. Book Ticket\n");
    printf("   4. Cancel Ticket\n");
    printf("   5. View Bookings (by Bus)\n");
    printf("   6. Track Bus\n");
    printf("   7. Show Next Arriving Bus\n");
    printf("   8. Simulate Bus Movement\n");
    printf("   9. View Cancellation History\n");
    printf("  10. ASCII Map (Bus Positions)\n");
    printf("  11. Google Maps API Design\n");
    printf("  12. Time Complexity Analysis\n");
    printf("  13. Waiting List (by Bus)\n");
    printf("   0. Exit\n");
    printSeparator('=', 50);
    printf("  Choice: ");
}

/* ─── Entry point ────────────────────────────────────────── */
int main(void) {
    SystemContext ctx;

    printf("\n");
    printSeparator('*', 60);
    printf("   BUS TRACKING & BOOKING SYSTEM\n");
    printf("   Data Structures Project | University Level\n");
    printSeparator('*', 60);
    printf("\n  Initialising system...\n");
    system_init(&ctx);

    int choice;
    while (1) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }
        getchar(); /* consume newline */

        switch (choice) {

            /* ── 1. Add Bus ── */
            case 1:
                addBus(&ctx);
                break;

            /* ── 2. View Buses ── */
            case 2:
                displayBuses(&ctx);
                break;

            /* ── 3. Book Ticket ── */
            case 3:
                bookTicket(&ctx);
                break;

            /* ── 4. Cancel Ticket ── */
            case 4:
                cancelTicket(&ctx);
                break;

            /* ── 5. View bookings for a bus ── */
            case 5: {
                if (ctx.bus_count == 0) {
                    printf("  No buses registered.\n");
                    break;
                }
                displayBuses(&ctx);
                int bid = getIntInput("\n  Enter Bus ID: ", 1, 9999);
                displayPassengerBookings(&ctx, bid);
                break;
            }

            /* ── 6. Track Bus ── */
            case 6:
                trackBus(&ctx);
                break;

            /* ── 7. Next Arriving Bus ── */
            case 7:
                showNextBus(&ctx);
                break;

            /* ── 8. Simulate movement ── */
            case 8:
                simulateMovement(&ctx);
                break;

            /* ── 9. Cancellation history ── */
            case 9:
                cancel_list_display(ctx.cancel_history);
                break;

            /* ── 10. ASCII Map ── */
            case 10:
                showGoogleMapsSimulation(&ctx);
                break;

            /* ── 11. API Design ── */
            case 11:
                printApiDesign();
                break;

            /* ── 12. Time complexities ── */
            case 12:
                printTimeComplex();
                break;

            /* ── 13. Waiting list for a bus ── */
            case 13: {
                if (ctx.bus_count == 0) {
                    printf("  No buses registered.\n");
                    break;
                }
                displayBuses(&ctx);
                int bid = getIntInput("\n  Enter Bus ID: ", 1, 9999);
                int idx = findBusById(&ctx, bid);
                if (idx < 0) {
                    printf("  [ERROR] Bus not found.\n");
                } else {
                    printHeader("WAITING LIST");
                    printf("  Bus: %s\n\n", ctx.buses[idx].bus_number);
                    pq_passenger_display(&ctx.buses[idx].waiting_list);
                }
                break;
            }

            /* ── 0. Exit ── */
            case 0:
                system_cleanup(&ctx);
                return 0;

            default:
                printf("  [!] Invalid choice. Please select 0-13.\n");
                break;
        }
    }
    return 0;
}
