/**
 * utils.c
 * ─────────────────────────────────────────────────────────────────────────
 * Shared utility functions: input validation, formatting, booking refs.
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/**
 * generateBookingRef
 * Creates a unique 10-char alphanumeric booking reference.
 * Format: BK-PPPP-BBBB  where P = passenger_id, B = bus_id (zero-padded)
 */
void generateBookingRef(char *out, int passenger_id, int bus_id) {
    snprintf(out, 16, "BK%04d%04d", passenger_id % 9999, bus_id % 9999);
}

/**
 * getIntInput
 * Prompts user for an integer in [min, max]. Retries on invalid input.
 */
int getIntInput(const char *prompt, int min, int max) {
    int val;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &val) == 1 && val >= min && val <= max) {
            getchar(); /* consume trailing newline */
            return val;
        }
        /* Flush bad input */
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        printf("  [!] Please enter a number between %d and %d.\n", min, max);
    }
}

/**
 * getStringInput
 * Prompts user for a non-empty string. Strips trailing newline.
 */
void getStringInput(const char *prompt, char *out, int max_len) {
    while (1) {
        printf("%s", prompt);
        if (fgets(out, max_len, stdin)) {
            out[strcspn(out, "\n")] = '\0';
            if (strlen(out) > 0) return;
        }
        printf("  [!] Input cannot be empty.\n");
    }
}

/**
 * clearScreen
 * Clears terminal (Unix / Windows compatible).
 */
void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/**
 * printSeparator
 * Prints a horizontal rule of 'width' characters.
 */
void printSeparator(char c, int width) {
    printf("  ");
    for (int i = 0; i < width; i++) putchar(c);
    putchar('\n');
}

/**
 * printHeader
 * Prints a styled section header.
 */
void printHeader(const char *title) {
    int width = 60;
    printf("\n");
    printSeparator('=', width);
    int pad = (width - (int)strlen(title)) / 2;
    printf("  ");
    for (int i = 0; i < pad; i++) putchar(' ');
    printf("%s\n", title);
    printSeparator('=', width);
}

/**
 * busStatusLabel
 */
const char *busStatusLabel(BusStatus s) {
    switch (s) {
        case BUS_ON_TIME:   return "On Time";
        case BUS_DELAYED:   return "Delayed";
        case BUS_ARRIVED:   return "Arrived";
        case BUS_CANCELLED: return "Cancelled";
        default:            return "Unknown";
    }
}

/**
 * printTimeComplex
 * Prints time complexity summary for the academic report.
 */
void printTimeComplex(void) {
    printHeader("TIME COMPLEXITY ANALYSIS");
    printf(
    "  Operation                    Best     Average  Worst\n"
    "  ─────────────────────────────────────────────────────\n"
    "  PQ Enqueue (bubble-up)       O(1)     O(log n) O(log n)\n"
    "  PQ Dequeue (sift-down)       O(1)     O(log n) O(log n)\n"
    "  PQ Peek                      O(1)     O(1)     O(1)\n"
    "  PQ Remove by ID              O(n)     O(n log n) O(n log n)\n"
    "  PQ Rebuild (n buses)         O(n log n) O(n log n) O(n log n)\n"
    "  findBusById (linear search)  O(1)     O(n)     O(n)\n"
    "  assignSeat (seat scan)       O(1)     O(n)     O(n)\n"
    "  calculateDistance (Haversine) O(1)    O(1)     O(1)\n"
    "  nearestBus                   O(n)     O(n)     O(n)\n"
    "  cancelTicket + promote       O(n)     O(n log n) O(n log n)\n"
    "  saveBookings (file write)    O(n)     O(n)     O(n)\n"
    "  cancel_list_add (prepend)    O(1)     O(1)     O(1)\n"
    "  cancel_list_display          O(n)     O(n)     O(n)\n"
    "\n"
    "  Space Complexities:\n"
    "  PassengerPQ (per bus)  : O(MAX_WAITING) = O(30) static\n"
    "  BusArrivalPQ           : O(MAX_BUSES)   = O(50) static\n"
    "  Cancel linked list     : O(k) dynamic where k = cancellations\n"
    "  Seat map (per bus)     : O(MAX_SEATS)   = O(60) static\n"
    "  Total static memory    : O(MAX_BUSES × MAX_SEATS) ≈ O(3000)\n"
    );
}
