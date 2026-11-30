#ifndef BT_TRIP_WINDOW_H
#define BT_TRIP_WINDOW_H
/* Blow Taxi 3.0: the high's screen effect over the game (src/trip_window.c) */
typedef void (*TripLogFn)(const char *format, ...);
void trip_window_start(TripLogFn log);
void trip_window_set(float level, int cls); /* 0 = nothing; cls: bt_trip_class */
#endif
