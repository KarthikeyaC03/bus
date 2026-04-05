/**
 * tracking.c
 * ─────────────────────────────────────────────────────────────────────────
 * Real-time bus location tracking simulation.
 *
 * Haversine Formula:
 *   Calculates great-circle distance between two GPS coordinates.
 *   a = sin²(Δlat/2) + cos(lat1) × cos(lat2) × sin²(Δlon/2)
 *   c = 2 × atan2(√a, √(1−a))
 *   d = R × c         where R = 6371 km
 *   Time: O(1)
 *
 * Location Simulation:
 *   Each call to updateBusLocation() moves the bus a fraction of the
 *   way toward its next stop based on speed and a simulated time step.
 *   Linear interpolation between lat/lon coordinates.
 *
 * PQ Rebuild:
 *   After every position update, pq_arrival_rebuild() reorders buses
 *   in the Min-Heap so showNextBus() is always accurate.
 * ─────────────────────────────────────────────────────────────────────────
 */

#include "bus_system.h"

/* ─── Math helpers ───────────────────────────────────────── */
static double deg2rad(double deg) { return deg * (PI / 180.0); }

/**
 * calculateDistance
 * Haversine formula: returns distance in kilometres.
 * Time: O(1)  Space: O(1)
 */
double calculateDistance(GpsCoord a, GpsCoord b) {
    double dlat = deg2rad(b.latitude  - a.latitude);
    double dlon = deg2rad(b.longitude - a.longitude);
    double lat1 = deg2rad(a.latitude);
    double lat2 = deg2rad(b.latitude);

    double h = sin(dlat/2)*sin(dlat/2)
             + cos(lat1)*cos(lat2)*sin(dlon/2)*sin(dlon/2);
    double c = 2.0 * atan2(sqrt(h), sqrt(1.0 - h));
    return EARTH_RADIUS_KM * c;
}

/**
 * updateBusLocation
 * Simulates bus movement toward its next stop.
 * Uses linear interpolation of lat/lon.
 * Time step assumed: 1 minute of simulated travel.
 */
void updateBusLocation(SystemContext *ctx, int bus_id) {
    int idx = findBusById(ctx, bus_id);
    if (idx < 0) {
        printf("  [ERROR] Bus ID %d not found.\n", bus_id);
        return;
    }

    Bus *b = &ctx->buses[idx];
    if (b->status == BUS_ARRIVED || b->status == BUS_CANCELLED) {
        printf("  [INFO] Bus %s is not active.\n", b->bus_number);
        return;
    }
    if (b->stop_count == 0) {
        printf("  [WARN] Bus has no stops configured.\n");
        return;
    }

    /* Determine next stop */
    int next_stop_idx = b->current_stop_index + 1;
    if (next_stop_idx >= b->stop_count) {
        b->status = BUS_ARRIVED;
        printf("  [INFO] Bus %s has ARRIVED at final stop: %s\n",
               b->bus_number,
               b->stops[b->stop_count - 1].name);
        return;
    }

    GpsCoord current  = b->current_position;
    GpsCoord target   = b->stops[next_stop_idx].coord;
    double   dist     = calculateDistance(current, target);
    double   step_km  = b->speed_kmh / 60.0;  /* distance per simulated minute */

    if (dist <= step_km) {
        /* Arrived at next stop */
        b->current_position   = target;
        b->current_stop_index = next_stop_idx;
        printf("  [BUS %s] ► Arrived at stop: %s (%.2f km from previous)\n",
               b->bus_number, b->stops[next_stop_idx].name, dist);

        if (next_stop_idx == b->stop_count - 1) {
            b->status = BUS_ARRIVED;
            printf("  [BUS %s] ✓ Reached FINAL DESTINATION.\n", b->bus_number);
        }
    } else {
        /* Interpolate position */
        double frac = step_km / dist;
        b->current_position.latitude  += frac * (target.latitude  - current.latitude);
        b->current_position.longitude += frac * (target.longitude - current.longitude);

        double remaining = dist - step_km;
        printf("  [BUS %s] → Moving toward '%s'  |  Remaining: %.2f km\n",
               b->bus_number,
               b->stops[next_stop_idx].name, remaining);
    }
}

/**
 * simulateMovement
 * Advances ALL active buses one time step and rebuilds arrival PQ.
 */
void simulateMovement(SystemContext *ctx) {
    printHeader("SIMULATE BUS MOVEMENT (1 min step)");
    for (int i = 0; i < ctx->bus_count; i++)
        updateBusLocation(ctx, ctx->buses[i].bus_id);

    /* Rebuild arrival PQ relative to Chennai Central (demo reference point) */
    GpsCoord chennai_central = {13.0827, 80.2707};
    pq_arrival_rebuild(ctx, chennai_central);
    printf("\n  [OK] Arrival priority queue rebuilt.\n");
}

/**
 * trackBus
 * Interactive: shows detailed tracking info for a specific bus.
 */
void trackBus(SystemContext *ctx) {
    printHeader("TRACK BUS");

    if (ctx->bus_count == 0) {
        printf("  No buses registered.\n");
        return;
    }
    displayBuses(ctx);

    int bus_id = getIntInput("\n  Enter Bus ID to track: ", 1, 9999);
    int idx    = findBusById(ctx, bus_id);
    if (idx < 0) {
        printf("  [ERROR] Bus ID %d not found.\n", bus_id);
        return;
    }

    Bus *b = &ctx->buses[idx];
    printSeparator('=', 60);
    printf("  Bus Number  : %s\n", b->bus_number);
    printf("  Route       : %s\n", b->route_name);
    printf("  Status      : %s\n", busStatusLabel(b->status));
    printf("  Speed       : %.1f km/h\n", b->speed_kmh);
    printf("  Position    : Lat %.4f, Lon %.4f\n",
           b->current_position.latitude, b->current_position.longitude);
    printSeparator('-', 60);

    printf("  %-5s %-22s %-14s %-10s\n", "#", "Stop Name", "Scheduled(min)", "Distance(km)");
    printSeparator('-', 55);
    for (int s = 0; s < b->stop_count; s++) {
        double dist = calculateDistance(b->current_position, b->stops[s].coord);
        char marker = (s == b->current_stop_index) ? '*' : ' ';
        printf("  %c%-4d %-22s %-14d %-10.2f\n",
               marker, s + 1,
               b->stops[s].name,
               b->stops[s].scheduled_minutes,
               dist);
    }

    if (b->current_stop_index + 1 < b->stop_count) {
        int next = b->current_stop_index + 1;
        double dist = calculateDistance(b->current_position, b->stops[next].coord);
        int eta = (b->speed_kmh > 0.1) ? (int)((dist / b->speed_kmh) * 60.0) : 999;
        printf("\n  ► Next Stop: %s  |  Distance: %.2f km  |  ETA: %d min\n",
               b->stops[next].name, dist, eta);
    }

    printf("  Seats Available: %d / %d\n", b->available_seats, b->total_seats);
    printf("  Waiting List   : %d passenger(s)\n", b->waiting_list.size);
    printSeparator('=', 60);
}

/**
 * showNextBus
 * Uses the arrival Min-Heap PQ to display the bus arriving soonest.
 */
void showNextBus(SystemContext *ctx) {
    printHeader("NEXT ARRIVING BUS");

    /* Ask for reference stop or use default */
    printf("  Enter your location (or press Enter for Chennai Central):\n");
    printf("  Latitude  [13.0827]: ");
    char buf[32];
    fgets(buf, sizeof(buf), stdin);
    buf[strcspn(buf, "\n")] = '\0';

    GpsCoord ref = {13.0827, 80.2707};
    if (strlen(buf) > 1) {
        ref.latitude = atof(buf);
        printf("  Longitude [80.2707]: ");
        fgets(buf, sizeof(buf), stdin);
        ref.longitude = atof(buf);
    }

    printf("\n  Reference Point: Lat %.4f, Lon %.4f\n", ref.latitude, ref.longitude);

    /* Rebuild PQ with current positions */
    pq_arrival_rebuild(ctx, ref);

    if (ctx->arrival_pq.size == 0) {
        printf("  [INFO] No active buses to track.\n");
        return;
    }

    /* Peek at minimum-ETA bus */
    BusArrivalNode top;
    pq_arrival_peek(&ctx->arrival_pq, &top);
    int bidx = findBusById(ctx, top.bus_id);

    printf("\n  ╔══════════════════════════════════════╗\n");
    printf("  ║       NEXT BUS ARRIVING              ║\n");
    printf("  ╠══════════════════════════════════════╣\n");
    if (bidx >= 0) {
        printf("  ║ Bus No  : %-27s║\n", ctx->buses[bidx].bus_number);
        printf("  ║ Route   : %-27s║\n", ctx->buses[bidx].route_name);
    }
    printf("  ║ ETA     : %-24d min║\n", top.effective_eta);
    printf("  ║ Distance: %-24.2f km ║\n", top.distance_km);
    printf("  ║ Status  : %-27s║\n", top.delay_minutes > 0 ? "DELAYED" : "ON TIME");
    printf("  ╚══════════════════════════════════════╝\n");

    /* Full ranked list */
    printf("\n  All Buses Ranked by Arrival:\n");
    pq_arrival_display(&ctx->arrival_pq, ctx);
}

/**
 * nearestBus
 * Returns GPS position of the nearest bus to a given user coordinate.
 * Sets *out_bus_id to that bus's ID.
 * Time: O(n)
 */
GpsCoord nearestBus(const SystemContext *ctx, GpsCoord user_loc, int *out_bus_id) {
    double   min_dist = 1e18;
    GpsCoord result   = {0.0, 0.0};
    *out_bus_id       = -1;

    for (int i = 0; i < ctx->bus_count; i++) {
        const Bus *b = &ctx->buses[i];
        if (b->status == BUS_CANCELLED) continue;
        double d = calculateDistance(user_loc, b->current_position);
        if (d < min_dist) {
            min_dist    = d;
            result      = b->current_position;
            *out_bus_id = b->bus_id;
        }
    }
    return result;
}
