#ifndef VELA_SENSOR_H
#define VELA_SENSOR_H

/*
 * vela_sensor.h -- NuttX uORB Sensor & GNSS Abstraction for Xiaomi Vela Native SDK
 *
 * Provides standard NuttX uORB topic structures (compatible with /dev/uorb/sensor_*)
 * for accelerometer, gyroscope, magnetometer, heart-rate/PPG, barometer, and GNSS.
 * Works identically on real hardware (POSIX open/read on /dev/uorb/) and PC Simulator.
 */

#include <stdint.h>
#include "vela_types.h"
#include "vela_platform.h"

/* Standard Apache NuttX uORB sensor data structs */
typedef struct {
    uint64_t timestamp; /* microseconds */
    float    x;         /* m/s^2 (accel), rad/s (gyro), uT (mag) */
    float    y;
    float    z;
    float    temperature;
} vela_sensor_3axis_t;

typedef struct {
    uint64_t timestamp;
    uint64_t time_utc;
    float    latitude;    /* degrees */
    float    longitude;   /* degrees */
    float    altitude;    /* meters above mean sea level */
    float    altitude_ellipsoid;
    float    eph;         /* horizontal accuracy (m) */
    float    epv;         /* vertical accuracy (m) */
    float    hdop;
    float    pdop;
    float    vdop;
    float    ground_speed;/* m/s */
    float    course;      /* heading radians */
    uint32_t satellites_used;
} vela_sensor_gnss_t;

/* Canonical NuttX uORB device paths observed on Xiaomi Vela retail firmwares */
#define VELA_UORB_ACCEL_PATH   "/dev/uorb/sensor_accel0"
#define VELA_UORB_GYRO_PATH    "/dev/uorb/sensor_gyro0"
#define VELA_UORB_MAG_PATH     "/dev/uorb/sensor_mag_uncal0"
#define VELA_UORB_PPG_PATH     "/dev/uorb/sensor_ppgd0"
#define VELA_UORB_LIGHT_PATH   "/dev/uorb/sensor_light0"
#define VELA_UORB_GNSS_PATH    "/dev/uorb/gnss_info0"
#define VELA_UORB_GPS_HW_PATH  "/dev/uorb/sensor_gps_factory0"
#define VELA_NFC_DEV_PATH      "/dev/nfc_sn100"

#if defined(VELA_SIMULATOR)
static inline int vela_sensor_open(const char *path) { (void)path; return -1; }
static inline int vela_sensor_read(int fd, void *buf, size_t len) { (void)fd; (void)buf; (void)len; return -1; }
static inline int vela_sensor_close(int fd) { (void)fd; return 0; }
#elif defined(VELA_ADDR_OPEN) && defined(VELA_ADDR_READ) && defined(VELA_ADDR_CLOSE)
typedef int (*vela_uorb_open_t)(const char *, int, ...);
typedef int (*vela_uorb_read_t)(int, void *, size_t);
typedef int (*vela_uorb_close_t)(int);

static inline int vela_sensor_open(const char *path)
{
    /* O_RDONLY | O_NONBLOCK (NuttX flags: O_RDONLY=1, O_NONBLOCK=0x40) */
    return VELA_THUMB_FN(vela_uorb_open_t, VELA_ADDR_OPEN)(path, 0x41);
}

static inline int vela_sensor_read(int fd, void *buf, size_t len)
{
    if (fd < 0) return -1;
    return VELA_THUMB_FN(vela_uorb_read_t, VELA_ADDR_READ)(fd, buf, len);
}

static inline int vela_sensor_close(int fd)
{
    if (fd < 0) return 0;
    return VELA_THUMB_FN(vela_uorb_close_t, VELA_ADDR_CLOSE)(fd);
}
#endif

#endif /* VELA_SENSOR_H */
