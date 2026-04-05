/**
 * maps_sim.c
 * ─────────────────────────────────────────────────────────────────────────
 * Google Maps Integration Simulation
 *
 * Since C cannot embed a browser/JS map, this module:
 *   1. Shows live bus coordinates in a terminal "ASCII map".
 *   2. Demonstrates the Haversine-based nearest-bus logic.
 *   3. Prints a pseudo Google Maps API design showing:
 *        - How the Directions API would be called (HTTP GET)
 *        - Example JSON responses
 *        - How our C system would integrate as a backend
 *   4. Shows the real-world extension path to a REST API backend.
 *
 * Production Extension Path:
 *   C backend (this code) ──→ libcurl HTTP calls ──→ Google Maps API
 *   Or expose this C core as a shared library (.so) used by a
 *   Node.js / Python backend that handles Maps API calls.
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/* ─── ASCII map grid dimensions ─────────────────────────── */
#define MAP_ROWS 20
#define MAP_COLS 60

/* Chennai bounding box (rough) */
#define MAP_LAT_MIN 12.88
#define MAP_LAT_MAX 13.20
#define MAP_LON_MIN 80.10
#define MAP_LON_MAX 80.35

/**
 * coord_to_grid
 * Maps a GPS coordinate to an ASCII grid cell.
 */
static void coord_to_grid(GpsCoord c, int *row, int *col) {
    double lat_range = MAP_LAT_MAX - MAP_LAT_MIN;
    double lon_range = MAP_LON_MAX - MAP_LON_MIN;
    *row = MAP_ROWS - 1 - (int)(((c.latitude  - MAP_LAT_MIN) / lat_range) * (MAP_ROWS - 1));
    *col =                (int)(((c.longitude - MAP_LON_MIN) / lon_range) * (MAP_COLS - 1));
    if (*row < 0)         *row = 0;
    if (*row >= MAP_ROWS) *row = MAP_ROWS - 1;
    if (*col < 0)         *col = 0;
    if (*col >= MAP_COLS) *col = MAP_COLS - 1;
}

/**
 * showGoogleMapsSimulation
 * Renders an ASCII terminal map with all active buses plotted.
 */
void showGoogleMapsSimulation(const SystemContext *ctx) {
    printHeader("BUS TRACKER – ASCII MAP (Chennai Region)");

    /* Initialise grid with spaces */
    char grid[MAP_ROWS][MAP_COLS + 1];
    for (int r = 0; r < MAP_ROWS; r++) {
        memset(grid[r], '.', MAP_COLS);
        grid[r][MAP_COLS] = '\0';
    }

    /* Plot buses on grid */
    for (int i = 0; i < ctx->bus_count; i++) {
        const Bus *b = &ctx->buses[i];
        if (b->status == BUS_CANCELLED) continue;
        int r, c;
        coord_to_grid(b->current_position, &r, &c);
        /* Use bus_id digit as marker, wrap at 9 */
        grid[r][c] = (char)('0' + (b->bus_id % 10));
    }

    /* Top border */
    printf("  N ");
    printSeparator('-', MAP_COLS + 2);
    printf("\n  ^ ");

    /* Print grid */
    for (int r = 0; r < MAP_ROWS; r++) {
        if (r == 0)       printf("|%s|\n    |", grid[r]);
        else if (r == MAP_ROWS - 1) printf("%s|\n  S ", grid[r]);
        else              printf("%s|\n    |", grid[r]);
    }

    /* Bottom border */
    printSeparator('-', MAP_COLS + 2);
    printf("\n  W");
    for (int c = 0; c < MAP_COLS / 2 - 1; c++) printf(" ");
    printf("E\n\n");

    /* Legend */
    printf("  Legend:\n");
    for (int i = 0; i < ctx->bus_count; i++) {
        const Bus *b = &ctx->buses[i];
        printf("    [%d] Bus %-12s  Lat: %.4f  Lon: %.4f  Status: %s\n",
               b->bus_id % 10,
               b->bus_number,
               b->current_position.latitude,
               b->current_position.longitude,
               busStatusLabel(b->status));
    }

    /* Nearest bus to Chennai Central */
    GpsCoord user = {13.0827, 80.2707};
    int nearest_id;
    nearestBus(ctx, user, &nearest_id);
    if (nearest_id >= 0) {
        int idx = findBusById(ctx, nearest_id);
        if (idx >= 0) {
            double dist = calculateDistance(user, ctx->buses[idx].current_position);
            printf("\n  ★ Nearest bus to your location: %s  (%.2f km away)\n",
                   ctx->buses[idx].bus_number, dist);
        }
    }
}

/**
 * printApiDesign
 * Demonstrates how the Google Maps Directions/Distance API
 * would integrate if this system were extended to a full backend.
 */
void printApiDesign(void) {
    printHeader("GOOGLE MAPS API INTEGRATION DESIGN");

    printf(
    "  ┌──────────────────────────────────────────────────────────┐\n"
    "  │           ARCHITECTURE OVERVIEW                          │\n"
    "  ├──────────────────────────────────────────────────────────┤\n"
    "  │  C Core (this program)                                   │\n"
    "  │     │                                                    │\n"
    "  │     ▼ compiled as shared library (libbustracker.so)      │\n"
    "  │  Node.js / Python REST Backend                           │\n"
    "  │     │                                                    │\n"
    "  │     ├── GET /api/buses/nearest?lat=X&lon=Y               │\n"
    "  │     ├── POST /api/book                                   │\n"
    "  │     └── GET /api/track/:busId                            │\n"
    "  │          │                                               │\n"
    "  │          ▼                                               │\n"
    "  │  Google Maps Platform APIs                               │\n"
    "  │     ├── Directions API  (route polylines)                │\n"
    "  │     ├── Distance Matrix API (ETA calculation)            │\n"
    "  │     └── Geocoding API (address → lat/lon)                │\n"
    "  └──────────────────────────────────────────────────────────┘\n\n"
    );

    printf("  ─── Pseudo Google Maps API Call (C + libcurl) ────────────\n\n");
    printf(
    "  /* C code using libcurl to call Directions API */\n"
    "  #include <curl/curl.h>\n\n"
    "  void get_directions(double origin_lat, double origin_lon,\n"
    "                      double dest_lat,   double dest_lon) {\n"
    "      char url[512];\n"
    "      snprintf(url, sizeof(url),\n"
    "          \"https://maps.googleapis.com/maps/api/directions/json\"\n"
    "          \"?origin=%%.6f,%%.6f&destination=%%.6f,%%.6f\"\n"
    "          \"&mode=driving&key=YOUR_API_KEY\",\n"
    "          origin_lat, origin_lon, dest_lat, dest_lon);\n\n"
    "      CURL *curl = curl_easy_init();\n"
    "      curl_easy_setopt(curl, CURLOPT_URL, url);\n"
    "      /* ... set write callback, perform, parse JSON ... */\n"
    "      curl_easy_cleanup(curl);\n"
    "  }\n\n"
    );

    printf("  ─── Example Google Maps API JSON Response ────────────────\n\n");
    printf(
    "  {\n"
    "    \"status\": \"OK\",\n"
    "    \"routes\": [{\n"
    "      \"legs\": [{\n"
    "        \"distance\": { \"text\": \"22.4 km\", \"value\": 22400 },\n"
    "        \"duration\": { \"text\": \"45 mins\",  \"value\": 2700  },\n"
    "        \"start_address\": \"Chennai Central, Chennai, TN\",\n"
    "        \"end_address\":   \"Tambaram, Chennai, TN\",\n"
    "        \"steps\": [\n"
    "          {\n"
    "            \"html_instructions\": \"Head south on Anna Salai\",\n"
    "            \"distance\": { \"value\": 5200 },\n"
    "            \"duration\": { \"value\": 720  },\n"
    "            \"start_location\": { \"lat\": 13.0827, \"lng\": 80.2707 },\n"
    "            \"end_location\":   { \"lat\": 13.0067, \"lng\": 80.2206 }\n"
    "          }\n"
    "        ]\n"
    "      }]\n"
    "    }]\n"
    "  }\n\n"
    );

    printf("  ─── How Our System Would Use This Response ───────────────\n\n");
    printf(
    "  1. Parse JSON with cJSON library (lightweight C JSON parser).\n"
    "  2. Extract 'duration.value' (seconds) → use as eta_minutes.\n"
    "  3. Extract step start_location / end_location → update RouteStop GPS.\n"
    "  4. Compare API duration vs our Haversine ETA → compute delay_minutes.\n"
    "  5. Feed updated ETAs into pq_arrival_rebuild() → PQ reorders itself.\n\n"
    );

    printf("  ─── Distance Matrix API for Multi-Stop Buses ─────────────\n\n");
    printf(
    "  GET https://maps.googleapis.com/maps/api/distancematrix/json\n"
    "    ?origins=13.0827,80.2707|13.0067,80.2206\n"
    "    &destinations=12.9675,80.1491|12.9249,80.1000\n"
    "    &mode=driving\n"
    "    &key=YOUR_API_KEY\n\n"
    "  → Returns NxM matrix of distances and times between all stops.\n"
    "  → We map each cell to a RouteStop pair and update scheduled_minutes.\n\n"
    );

    printf("  ─── Possible Improvements ────────────────────────────────\n\n");
    printf(
    "  1. Real-time tracking: Integrate GPS hardware (UART NMEA data).\n"
    "  2. REST backend: Expose C logic via WebAssembly or CGI.\n"
    "  3. WebSocket push: Notify waiting-list passengers on seat open.\n"
    "  4. QR code tickets: Generate SVG QR from booking_ref.\n"
    "  5. Multi-city routing: Graph-based Dijkstra for connecting buses.\n"
    "  6. Payment integration: Razorpay / Stripe API for ticket payment.\n"
    "  7. Analytics: Track peak hours using booking_time histograms.\n"
    "  8. Admin dashboard: ncurses TUI for real-time monitoring.\n"
    );
}
