/**
 * bus_system.h
 * Central header for the Bus Tracking & Booking System
 * Data Structures Project - University Level
 *
 * Architecture:
 *   - Priority Queue (Max-Heap) for passenger booking priority
 *   - Priority Queue (Min-Heap) for bus arrival tracking
 *   - Linked list for cancellation history
 *   - File I/O for persistent booking records
 *
 * Time Complexities (documented per module):
 *   - Enqueue/Dequeue: O(log n)
 *   - Haversine distance: O(1)
 *   - Bus search by ID: O(n)
 */

#ifndef BUS_SYSTEM_H
#define BUS_SYSTEM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

/* ─── Constants ─────────────────────────────────────────── */
#define MAX_BUSES           50
#define MAX_SEATS           60
#define MAX_WAITING         30
#define MAX_NAME_LEN        64
#define MAX_ROUTE_LEN       128
#define MAX_STOPS           20
#define BOOKING_FILE        "bookings.dat"
#define BUS_FILE            "buses.dat"
#define EARTH_RADIUS_KM     6371.0
#define PI                  3.14159265358979323846

/* ─── Passenger Priority Levels ─────────────────────────── */
typedef enum {
    PRIORITY_EMERGENCY   = 4,   /* Ambulance / critical cases     */
    PRIORITY_SENIOR      = 3,   /* Senior citizens (60+)          */
    PRIORITY_WOMEN_CHILD = 2,   /* Women / children               */
    PRIORITY_REGULAR     = 1    /* General public                 */
} PassengerPriority;

/* ─── Bus Status ─────────────────────────────────────────── */
typedef enum {
    BUS_ON_TIME   = 0,
    BUS_DELAYED   = 1,
    BUS_ARRIVED   = 2,
    BUS_CANCELLED = 3
} BusStatus;

/* ─── GPS Coordinate ─────────────────────────────────────── */
typedef struct {
    double latitude;
    double longitude;
} GpsCoord;

/* ─── Route Stop ─────────────────────────────────────────── */
typedef struct {
    char     name[MAX_NAME_LEN];
    GpsCoord coord;
    int      scheduled_minutes; /* minutes from route start */
} RouteStop;

/* ─── Passenger ──────────────────────────────────────────── */
typedef struct {
    int               passenger_id;
    char              name[MAX_NAME_LEN];
    int               age;
    PassengerPriority priority;
    int               seat_number;   /* 0 = not yet assigned   */
    int               bus_id;
    char              booking_ref[16];
    time_t            booking_time;
    int               is_waiting;    /* 1 = on waiting list    */
} Passenger;

/* ─── Passenger Priority Queue Node (Max-Heap) ───────────── */
typedef struct {
    Passenger passenger;
    int       heap_key;   /* derived: priority * 1000 + booking_order */
} PassengerHeapNode;

/* ─── Passenger Priority Queue (Max-Heap) ───────────────── */
typedef struct {
    PassengerHeapNode data[MAX_WAITING + 1];
    int               size;
} PassengerPQ;

/* ─── Bus Tracking Heap Node (Min-Heap by arrival) ──────── */
typedef struct {
    int    bus_id;
    double distance_km;       /* distance from tracked stop    */
    int    eta_minutes;       /* estimated arrival in minutes  */
    int    delay_minutes;     /* 0 = on time                   */
    int    effective_eta;     /* eta + delay (heap key)        */
} BusArrivalNode;

/* ─── Bus Arrival Priority Queue (Min-Heap) ─────────────── */
typedef struct {
    BusArrivalNode data[MAX_BUSES + 1];
    int            size;
} BusArrivalPQ;

/* ─── Cancellation Node (Linked List) ───────────────────── */
typedef struct CancelNode {
    char              booking_ref[16];
    int               passenger_id;
    int               bus_id;
    int               seat_number;
    time_t            cancel_time;
    struct CancelNode *next;
} CancelNode;

/* ─── Bus ────────────────────────────────────────────────── */
typedef struct {
    int         bus_id;
    char        bus_number[16];        /* e.g. "TN01AB1234"         */
    char        route_name[MAX_ROUTE_LEN];
    int         total_seats;
    int         available_seats;
    BusStatus   status;
    GpsCoord    current_position;
    double      speed_kmh;
    RouteStop   stops[MAX_STOPS];
    int         stop_count;
    int         current_stop_index;
    PassengerPQ waiting_list;          /* per-bus waiting list PQ  */

    /* Seat map: 0 = free, passenger_id otherwise */
    int         seat_map[MAX_SEATS + 1];
} Bus;

/* ─── System Context (replaces globals) ─────────────────── */
typedef struct {
    Bus           buses[MAX_BUSES];
    int           bus_count;
    Passenger     bookings[MAX_BUSES * MAX_SEATS];
    int           booking_count;
    CancelNode   *cancel_history;      /* head of linked list      */
    int           next_passenger_id;
    int           next_booking_serial;
    BusArrivalPQ  arrival_pq;          /* global arrival tracker   */
} SystemContext;

/* ─── Function Prototypes ────────────────────────────────── */

/* bus_manager.c */
int  addBus(SystemContext *ctx);
void displayBuses(const SystemContext *ctx);
int  findBusById(const SystemContext *ctx, int bus_id);
int  findBusByNumber(const SystemContext *ctx, const char *number);
void saveBuses(const SystemContext *ctx);
void loadBuses(SystemContext *ctx);

/* booking.c */
int  bookTicket(SystemContext *ctx);
int  cancelTicket(SystemContext *ctx);
void displayPassengerBookings(const SystemContext *ctx, int bus_id);
void saveBookings(const SystemContext *ctx);
void loadBookings(SystemContext *ctx);
const char *priorityLabel(PassengerPriority p);

/* tracking.c */
void trackBus(SystemContext *ctx);
void updateBusLocation(SystemContext *ctx, int bus_id);
void showNextBus(SystemContext *ctx);
void simulateMovement(SystemContext *ctx);
double calculateDistance(GpsCoord a, GpsCoord b);
GpsCoord nearestBus(const SystemContext *ctx, GpsCoord user_loc, int *out_bus_id);

/* priority_queue.c  – Passenger Max-Heap */
void pq_passenger_init(PassengerPQ *pq);
int  pq_passenger_enqueue(PassengerPQ *pq, Passenger p, int serial);
int  pq_passenger_dequeue(PassengerPQ *pq, Passenger *out);
int  pq_passenger_peek(const PassengerPQ *pq, Passenger *out);
int  pq_passenger_remove_by_id(PassengerPQ *pq, int passenger_id);
void pq_passenger_display(const PassengerPQ *pq);

/* priority_queue.c  – Bus Arrival Min-Heap */
void pq_arrival_init(BusArrivalPQ *pq);
int  pq_arrival_enqueue(BusArrivalPQ *pq, BusArrivalNode node);
int  pq_arrival_dequeue(BusArrivalPQ *pq, BusArrivalNode *out);
int  pq_arrival_peek(const BusArrivalPQ *pq, BusArrivalNode *out);
void pq_arrival_rebuild(SystemContext *ctx, GpsCoord ref_stop);
void pq_arrival_display(const BusArrivalPQ *pq, const SystemContext *ctx);

/* cancel_list.c */
void  cancel_list_add(CancelNode **head, const Passenger *p, int seat);
void  cancel_list_display(const CancelNode *head);
void  cancel_list_free(CancelNode **head);

/* maps_sim.c */
void  showGoogleMapsSimulation(const SystemContext *ctx);
void  printApiDesign(void);

/* utils.c */
void  generateBookingRef(char *out, int passenger_id, int bus_id);
int   getIntInput(const char *prompt, int min, int max);
void  getStringInput(const char *prompt, char *out, int max_len);
void  clearScreen(void);
void  printSeparator(char c, int width);
void  printHeader(const char *title);
const char *busStatusLabel(BusStatus s);
void  printTimeComplex(void);

#endif /* BUS_SYSTEM_H */
