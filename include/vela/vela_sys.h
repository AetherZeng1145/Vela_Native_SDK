#ifndef VELA_SYS_H
#define VELA_SYS_H

#include "vela_types.h"
#include "vela_platform.h"

/* NuttX syslog priorities */
enum {
    VELA_LOG_EMERG   = 0,
    VELA_LOG_ALERT   = 1,
    VELA_LOG_CRIT    = 2,
    VELA_LOG_ERR     = 3,
    VELA_LOG_WARNING = 4,
    VELA_LOG_NOTICE  = 5,
    VELA_LOG_INFO    = 6,
    VELA_LOG_DEBUG   = 7,
};

#ifndef LOG_ERR
#  define LOG_ERR     VELA_LOG_ERR
#  define LOG_WARNING VELA_LOG_WARNING
#  define LOG_WARN    VELA_LOG_WARNING
#  define LOG_INFO    VELA_LOG_INFO
#  define LOG_DEBUG   VELA_LOG_DEBUG
#endif

typedef int (*vela_syslog_t)(int priority, const char *fmt, ...);
typedef int (*vela_snprintf_t)(char *buf, size_t size, const char *fmt, ...);

#if defined(VELA_SIMULATOR)
#  define vela_syslog   vela_sim_syslog
#  define syslog        vela_sim_syslog
#  define vela_snprintf snprintf
#else
#  ifdef VELA_ADDR_SYSLOG
#    define vela_syslog   VELA_THUMB_FN(vela_syslog_t, VELA_ADDR_SYSLOG)
#    define syslog        vela_syslog
#  endif

#  ifdef VELA_ADDR_SNPRINTF
#    define vela_snprintf VELA_THUMB_FN(vela_snprintf_t, VELA_ADDR_SNPRINTF)
#    define snprintf      vela_snprintf
#  endif
#endif

/* ============================================================================
 * Self-contained inline memory & string helpers (zero libc / __aeabi_* deps!)
 * ============================================================================ */

static inline void *vela_memset(void *dst, int val, size_t n)
{
    uint8_t *p = (uint8_t *)dst;
    uint8_t b = (uint8_t)val;
    for (size_t i = 0; i < n; i++) {
        p[i] = b;
    }
    return dst;
}

static inline void *vela_memcpy(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dst;
}

static inline size_t vela_strlen(const char *s)
{
    size_t n = 0;
    if (!s) return 0;
    while (s[n] != '\0') n++;
    return n;
}

static inline int vela_strcmp(const char *a, const char *b)
{
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return (int)(unsigned char)(*a) - (int)(unsigned char)(*b);
}

static inline char *vela_strncpy(char *dst, const char *src, size_t n)
{
    size_t i = 0;
    if (n == 0) return dst;
    for (; i + 1 < n && src[i] != '\0'; i++) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
    return dst;
}

/* Lightweight integer formatter (safe even on targets without snprintf bound) */
static inline int vela_i32_to_str(int32_t value, char *buf, size_t cap)
{
    char tmp[16];
    size_t n = 0;
    uint32_t u;
    bool neg = false;

    if (!buf || cap < 2) return 0;
    if (value < 0) {
        neg = true;
        u = (uint32_t)(-(value + 1)) + 1u;
    } else {
        u = (uint32_t)value;
    }
    do {
        tmp[n++] = (char)('0' + (u % 10u));
        u /= 10u;
    } while (u != 0u && n < sizeof(tmp));

    size_t pos = 0;
    if (neg && pos + 1 < cap) {
        buf[pos++] = '-';
    }
    while (n > 0 && pos + 1 < cap) {
        buf[pos++] = tmp[--n];
    }
    buf[pos] = '\0';
    return (int)pos;
}

#endif /* VELA_SYS_H */
