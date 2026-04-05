/**
 * bus_manager.c
 * ─────────────────────────────────────────────────────────────────────────
 * Handles bus registration, display, persistence (file I/O), and lookup.
 *
 * Pre-loaded sample buses are inserted at system init to demonstrate
 * a realistic Tamil Nadu / Chennai bus network scenario.
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/* ─── Internal helper: assign a free bus_id ─────────────── */
static int next_bus_id(const SystemContext *ctx) {
    int max_id = 0;
    for (int i = 0; i < ctx->bus_count; i++)
        if (ctx->buses[i].bus_id > max_id)
            max_id = ctx->buses[i].bus_id;
    return max_id + 1;
}

/**
 * addBus
 * Interactive prompt to register a new bus in the system.
 * Validates seat count and initialises all internal structures.
 * Returns the index of the newly added bus, or -1 on error.
 */
int addBus(SystemContext *ctx) {
    if (ctx->bus_count >= MAX_BUSES) {
        printf("  [ERROR] Maximum bus capacity (%d) reached.\n", MAX_BUSES);
        return -1;
    }

    Bus *b = &ctx->buses[ctx->bus_count];
    memset(b, 0, sizeof(Bus));
    pq_passenger_init(&b->waiting_list);

    printHeader("REGISTER NEW BUS");

    b->bus_id = next_bus_id(ctx);
    printf("  Assigned Bus ID: %d\n\n", b->bus_id);

    getStringInput("  Bus Number (e.g. TN01AB1234) : ", b->bus_number, 16);
    getStringInput("  Route Name                   : ", b->route_name, MAX_ROUTE_LEN);

    b->total_seats     = getIntInput("  Total Seats (10-60)          : ", 10, 60);
    b->available_seats = b->total_seats;
    b->speed_kmh       = (double)getIntInput("  Average Speed km/h (20-100)  : ", 20, 100);
    b->status          = BUS_ON_TIME;

    /* Current GPS position */
    printf("\n  --- Current GPS Position ---\n");
    printf("  Latitude  (e.g. 13.0827): ");
    scanf("%lf", &b->current_position.latitude);
    printf("  Longitude (e.g. 80.2707): ");
    scanf("%lf", &b->current_position.longitude);
    getchar(); /* consume newline */

    /* Add stops */
    b->stop_count = getIntInput("\n  Number of Stops (2-10)       : ", 2, 10);
    printf("\n  Enter Stop Details:\n");
    for (int i = 0; i < b->stop_count; i++) {
        printf("\n  Stop %d:\n", i + 1);
        printf("    Name: ");
        fgets(b->stops[i].name, MAX_NAME_LEN, stdin);
        b->stops[i].name[strcspn(b->stops[i].name, "\n")] = '\0';
        printf("    Lat : ");  scanf("%lf", &b->stops[i].coord.latitude);
        printf("    Lon : ");  scanf("%lf", &b->stops[i].coord.longitude);
        printf("    ETA from start (min): ");
        scanf("%d", &b->stops[i].scheduled_minutes);
        getchar();
    }

    b->current_stop_index = 0;
    memset(b->seat_map, 0, sizeof(b->seat_map));

    ctx->bus_count++;
    printf("\n  [OK] Bus '%s' (ID %d) registered successfully.\n",
           b->bus_number, b->bus_id);

    saveBuses(ctx);
    return ctx->bus_count - 1;
}

/**
 * displayBuses
 * Prints a formatted table of all registered buses.
 */
void displayBuses(const SystemContext *ctx) {
    printHeader("REGISTERED BUSES");
    if (ctx->bus_count == 0) {
        printf("  No buses registered yet.\n");
        return;
    }

    printf("  %-5s %-14s %-28s %-8s %-8s %-10s\n",
           "ID", "Bus No.", "Route", "Total", "Avail", "Status");
    printSeparator('-', 80);

    for (int i = 0; i < ctx->bus_count; i++) {
        const Bus *b = &ctx->buses[i];
        printf("  %-5d %-14s %-28s %-8d %-8d %-10s\n",
               b->bus_id, b->bus_number,
               b->route_name,
               b->total_seats, b->available_seats,
               busStatusLabel(b->status));
    }

    printf("\n  Total: %d bus(es) registered.\n", ctx->bus_count);
}

/**
 * findBusById
 * Linear search for bus index by ID. O(n)
 * Returns index in buses[], or -1 if not found.
 */
int findBusById(const SystemContext *ctx, int bus_id) {
    for (int i = 0; i < ctx->bus_count; i++)
        if (ctx->buses[i].bus_id == bus_id)
            return i;
    return -1;
}

/**
 * findBusByNumber
 * Linear search by bus number string. O(n)
 */
int findBusByNumber(const SystemContext *ctx, const char *number) {
    for (int i = 0; i < ctx->bus_count; i++)
        if (strcmp(ctx->buses[i].bus_number, number) == 0)
            return i;
    return -1;
}

/**
 * saveBuses
 * Persists bus data to binary file.
 * Saves bus_count followed by each Bus struct.
 * NOTE: We exclude the PassengerPQ pointer-based linked nodes,
 *       so we save the PQ array inline (it's a static array struct).
 */
void saveBuses(const SystemContext *ctx) {
    FILE *fp = fopen(BUS_FILE, "wb");
    if (!fp) {
        printf("  [WARN] Could not save buses to '%s'.\n", BUS_FILE);
        return;
    }
    fwrite(&ctx->bus_count, sizeof(int), 1, fp);
    for (int i = 0; i < ctx->bus_count; i++)
        fwrite(&ctx->buses[i], sizeof(Bus), 1, fp);
    fclose(fp);
}

/**
 * loadBuses
 * Loads bus data from binary file.
 */
void loadBuses(SystemContext *ctx) {
    FILE *fp = fopen(BUS_FILE, "rb");
    if (!fp) return;  /* first run: file doesn't exist yet */

    fread(&ctx->bus_count, sizeof(int), 1, fp);
    if (ctx->bus_count > MAX_BUSES) ctx->bus_count = MAX_BUSES;
    for (int i = 0; i < ctx->bus_count; i++)
        fread(&ctx->buses[i], sizeof(Bus), 1, fp);
    fclose(fp);
    printf("  [INFO] Loaded %d bus(es) from '%s'.\n", ctx->bus_count, BUS_FILE);
}

/**
 * preloadSampleBuses
 * Seeds the system with realistic Chennai-area bus data for demonstration.
 * Called only when no file exists on first run.
 */
void preloadSampleBuses(SystemContext *ctx) {
    /* ── Bus 1: Chennai Central → Tambaram ── */
    {
        Bus *b = &ctx->buses[ctx->bus_count];
        memset(b, 0, sizeof(Bus));
        pq_passenger_init(&b->waiting_list);
        b->bus_id          = 1;
        strcpy(b->bus_number, "TN01G9201");
        strcpy(b->route_name, "Chennai Central → Tambaram");
        b->total_seats     = 40;
        b->available_seats = 40;
        b->speed_kmh       = 45.0;
        b->status          = BUS_ON_TIME;
        b->current_position = (GpsCoord){13.0827, 80.2707}; /* Central */

        b->stops[0] = (RouteStop){"Chennai Central",   {13.0827, 80.2707},  0};
        b->stops[1] = (RouteStop){"Guindy",            {13.0067, 80.2206}, 25};
        b->stops[2] = (RouteStop){"St. Thomas Mount",  {12.9927, 80.1698}, 35};
        b->stops[3] = (RouteStop){"Pallavaram",        {12.9675, 80.1491}, 45};
        b->stops[4] = (RouteStop){"Tambaram",          {12.9249, 80.1000}, 60};
        b->stop_count = 5;
        ctx->bus_count++;
    }

    /* ── Bus 2: T.Nagar → Velachery ── */
    {
        Bus *b = &ctx->buses[ctx->bus_count];
        memset(b, 0, sizeof(Bus));
        pq_passenger_init(&b->waiting_list);
        b->bus_id          = 2;
        strcpy(b->bus_number, "TN09C4488");
        strcpy(b->route_name, "T.Nagar → Velachery");
        b->total_seats     = 30;
        b->available_seats = 30;
        b->speed_kmh       = 35.0;
        b->status          = BUS_ON_TIME;
        b->current_position = (GpsCoord){13.0418, 80.2341}; /* T.Nagar */

        b->stops[0] = (RouteStop){"T.Nagar",     {13.0418, 80.2341},  0};
        b->stops[1] = (RouteStop){"Kodambakkam", {13.0527, 80.2229}, 10};
        b->stops[2] = (RouteStop){"Ashok Nagar", {13.0338, 80.2124}, 20};
        b->stops[3] = (RouteStop){"Velachery",   {12.9815, 80.2180}, 35};
        b->stop_count = 4;
        ctx->bus_count++;
    }

    /* ── Bus 3: Koyambedu → Anna Nagar ── */
    {
        Bus *b = &ctx->buses[ctx->bus_count];
        memset(b, 0, sizeof(Bus));
        pq_passenger_init(&b->waiting_list);
        b->bus_id          = 3;
        strcpy(b->bus_number, "TN22F3310");
        strcpy(b->route_name, "Koyambedu → Anna Nagar");
        b->total_seats     = 50;
        b->available_seats = 50;
        b->speed_kmh       = 40.0;
        b->status          = BUS_DELAYED;
        b->current_position = (GpsCoord){13.0694, 80.1948}; /* Koyambedu */

        b->stops[0] = (RouteStop){"Koyambedu",    {13.0694, 80.1948},  0};
        b->stops[1] = (RouteStop){"Anna Nagar W", {13.0850, 80.2101}, 15};
        b->stops[2] = (RouteStop){"Anna Nagar E", {13.0878, 80.2205}, 25};
        b->stop_count = 3;
        ctx->bus_count++;
    }

    printf("  [INFO] Sample bus data preloaded (%d buses).\n", ctx->bus_count);
    saveBuses(ctx);
}
