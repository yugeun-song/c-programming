#if !defined(_WIN32)
#define _POSIX_C_SOURCE 199309L
#endif

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

#define likely(x) __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)

/* 16KB data to ensure L1 Data Cache hits (typically 32KB) */
#define ARR_SIZE 4096U
#define SKEWED_LOOPS 2500U
#define CONTROL_LOOPS 300U
#define DEFAULT_TRIALS 15U
#define DEFAULT_GAP_MS 100U
#define MAX_TRIALS 1000U
#define WAKEUP_SECONDS 0.01

/* 99.99% hot / 0.01% cold (1 in 10,000), matching rare kernel/error paths */
#define SKEWED_COLD_PPM 100U
#define CONTROL_COLD_PPM 500000U
#define PPM_SCALE 1000000U

/* 128-byte alignment covers both 64B (x86_64/ARM/RISC-V) and 128B (Apple Silicon) cache lines */
#define BENCH_FUNC_ATTR __attribute__((noinline, aligned(128)))

/* Instruction Cache Displacement & Optimization Barriers */
#if defined(__aarch64__)
/* AArch64: 128 NOPs = 512 bytes. memory clobber to prevent CSEL/CINC */
#define HEAVY_COLD_PATH()        \
    asm volatile(".rept 128\n\t" \
                 "nop\n\t"       \
                 ".endr")
#define PREVENT_OPTIMIZE() asm volatile("" : : : "memory")
#define TARGET_ARCH_NAME "ARM64 (AArch64)"
#elif defined(__x86_64__)
/* x86_64: 512 NOPs = 512 bytes */
#define HEAVY_COLD_PATH() asm volatile(".fill 512, 1, 0x90")
#define PREVENT_OPTIMIZE() asm volatile("" : : : "memory")
#define TARGET_ARCH_NAME "x86_64"
#elif defined(__riscv) && (__riscv_xlen == 64 || __riscv_xlen == 32)
/* RISC-V (RV64/RV32): 128 uncompressed 4-byte NOPs = 512 bytes */
#define HEAVY_COLD_PATH()            \
    asm volatile(".option push\n\t"  \
                 ".option norvc\n\t" \
                 ".rept 128\n\t"     \
                 "nop\n\t"           \
                 ".endr\n\t"         \
                 ".option pop")
#define PREVENT_OPTIMIZE() asm volatile("" : : : "memory")
#if __riscv_xlen == 64
#define TARGET_ARCH_NAME "RISC-V (RV64)"
#else
#define TARGET_ARCH_NAME "RISC-V (RV32)"
#endif
#else
#error "Unsupported architecture. Requires x86_64, AArch64, RISC-V (RV64), or RISC-V (RV32)."
#endif

#define NO_HINT(x) (x)

/*
 * Fast-path early return: `val == 0` is true 99.99% of the time in the skewed
 * workload. Without a hint, both GCC and Clang statically predict `== 0` with
 * an early return as false, placing the 512-byte cold path inline so the hot
 * path takes a forward jump over 8 cache lines (4 on 128B-line CPUs) on every
 * call. With likely(), the hot path falls straight through within one line.
 */
#define DEFINE_FASTPATH(name, cond_macro)                           \
    static BENCH_FUNC_ATTR uint64_t name(int32_t val, uint64_t acc) \
    {                                                               \
        if (cond_macro(val == 0)) {                                 \
            PREVENT_OPTIMIZE();                                     \
            return acc + 1;                                         \
        }                                                           \
        HEAVY_COLD_PATH();                                          \
        return acc - 1;                                             \
    }

DEFINE_FASTPATH(step_default, NO_HINT)
DEFINE_FASTPATH(step_likely, likely)
DEFINE_FASTPATH(step_unlikely, unlikely)

typedef uint64_t (*step_fn)(int32_t, uint64_t);

struct summary_stats {
    double median;
    double q1;
    double q3;
    double iqr;
    double min;
    double max;
};

static inline double monotonic_seconds(void)
{
#if defined(_WIN32)
    static LARGE_INTEGER freq = { 0 };
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
#endif
}

static void sleep_ms(unsigned int ms)
{
    if (ms == 0U) {
        return;
    }
#if defined(_WIN32)
    Sleep(ms);
#else
    struct timespec req;
    req.tv_sec = (time_t)(ms / 1000U);
    req.tv_nsec = (long)(ms % 1000U) * 1000000L;
    while (nanosleep(&req, &req) == -1 && errno == EINTR) {
    }
#endif
}

/* Portable, deterministic splitmix64 PRNG (avoids platform RAND_MAX differences) */
static uint64_t next_u64(uint64_t *mut_state)
{
    uint64_t z = (*mut_state += UINT64_C(0x9e3779b97f4a7c15));
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    return z ^ (z >> 31);
}

static size_t sample_data(int32_t *mut_data, uint64_t *mut_rng, uint32_t cold_ppm)
{
    /* Upper 32 bits scaled by exact threshold avoids modulo bias */
    uint64_t threshold = ((uint64_t)cold_ppm << 32) / PPM_SCALE;
    size_t cold_count = 0;

    for (size_t i = 0; i < ARR_SIZE; ++i) {
        uint64_t r = next_u64(mut_rng) >> 32;
        if (r < threshold) {
            mut_data[i] = 1;
            ++cold_count;
        } else {
            mut_data[i] = 0;
        }
    }

    return cold_count;
}

static int compare_double(const void *lhs, const void *rhs)
{
    double a = *(const double *)lhs;
    double b = *(const double *)rhs;

    return (a > b) - (a < b);
}

static double quantile_sorted(const double *sorted, size_t n, double p)
{
    if (n == 1U) {
        return sorted[0];
    }
    double pos = p * (double)(n - 1U);
    size_t lo = (size_t)pos;
    size_t hi = (lo + 1U < n) ? (lo + 1U) : lo;
    double frac = pos - (double)lo;
    return sorted[lo] + frac * (sorted[hi] - sorted[lo]);
}

static struct summary_stats compute_stats(double *mut_values, size_t n)
{
    qsort(mut_values, n, sizeof(double), compare_double);

    struct summary_stats st;
    st.min = mut_values[0];
    st.max = mut_values[n - 1U];
    st.q1 = quantile_sorted(mut_values, n, 0.25);
    st.median = quantile_sorted(mut_values, n, 0.50);
    st.q3 = quantile_sorted(mut_values, n, 0.75);
    st.iqr = st.q3 - st.q1;
    return st;
}

static BENCH_FUNC_ATTR uint64_t run_workload(step_fn fn, const int32_t *data, size_t loops)
{
    uint64_t acc = 0;

    for (size_t i = 0; i < loops; ++i) {
        for (size_t j = 0; j < ARR_SIZE; ++j) {
            acc = fn(data[j], acc);
        }
    }

    return acc;
}

static void spin_wakeup(const int32_t *data)
{
    double start = monotonic_seconds();
    volatile uint64_t sink = 0;

    do {
        sink += run_workload(step_default, data, 50U);
    } while (monotonic_seconds() - start < WAKEUP_SECONDS);
    (void)sink;
}

static int measure_scenario(const char *title, int32_t *mut_data, uint64_t seed, uint32_t cold_ppm,
                            size_t loops, size_t trials, unsigned int gap_ms)
{
    double *times[3] = { NULL, NULL, NULL };
    double *ratios[3] = { NULL, NULL, NULL };
    size_t wins[3] = { 0, 0, 0 };
    uint64_t total_sums[3] = { 0, 0, 0 };

    for (size_t i = 0; i < 3; ++i) {
        times[i] = malloc(trials * sizeof(double));
        ratios[i] = malloc(trials * sizeof(double));
        if (times[i] == NULL || ratios[i] == NULL) {
            fprintf(stderr, "[ERROR] %s:%d - Memory allocation failed: %s\n", __FILE__, __LINE__,
                    strerror(errno));
            for (size_t j = 0; j < 3; ++j) {
                free(times[j]);
                free(ratios[j]);
            }
            return -1;
        }
    }

    step_fn fns[3] = { step_default, step_likely, step_unlikely };
    uint64_t rng = seed;
    size_t total_cold = 0;

    /*
     * Each trial independently resamples mut_data[], pauses for gap_ms, wakes CPU
     * frequency briefly, and measures all 3 variants in rotated order.
     */
    for (size_t t = 0; t < trials; ++t) {
        if (t > 0U) {
            sleep_ms(gap_ms);
        }

        total_cold += sample_data(mut_data, &rng, cold_ppm);
        spin_wakeup(mut_data);

        uint64_t trial_sums[3] = { 0, 0, 0 };
        for (size_t k = 0; k < 3; ++k) {
            size_t idx = (t + k) % 3;
            double start = monotonic_seconds();
            trial_sums[idx] = run_workload(fns[idx], mut_data, loops);
            times[idx][t] = monotonic_seconds() - start;
            total_sums[idx] += trial_sums[idx];
        }

        if (trial_sums[0] != trial_sums[1] || trial_sums[0] != trial_sums[2]) {
            fprintf(stderr, "[ERROR] Checksum mismatch on trial %zu\n", t);
            for (size_t j = 0; j < 3; ++j) {
                free(times[j]);
                free(ratios[j]);
            }
            return -1;
        }

        for (size_t i = 0; i < 3; ++i) {
            ratios[i][t] = times[0][t] / times[i][t];
            if (times[i][t] < times[0][t]) {
                ++wins[i];
            }
        }
    }

    double observed_cold_pct = 100.0 * (double)total_cold / (double)(trials * (size_t)ARR_SIZE);
    printf("%s (trials=%zu, gap=%ums, sampled cold=%.4f%%)\n", title, trials, gap_ms,
           observed_cold_pct);

    const char *labels[3] = {
        "1. Default  (No Hint)",
        "2. Likely   (Correct)",
        "3. Unlikely (Wrong)  ",
    };

    for (size_t i = 0; i < 3; ++i) {
        struct summary_stats ts = compute_stats(times[i], trials);
        struct summary_stats rs = compute_stats(ratios[i], trials);

        if (i == 0U) {
            printf("  %s : med=%7.3f ms (IQR=%5.3f, min=%7.3f, max=%7.3f) | baseline\n",
                   labels[i], ts.median * 1e3, ts.iqr * 1e3, ts.min * 1e3, ts.max * 1e3);
        } else {
            printf("  %s : med=%7.3f ms (IQR=%5.3f, min=%7.3f, max=%7.3f) | "
                   "paired=%.2fx [%.2f..%.2f], wins=%zu/%zu\n",
                   labels[i], ts.median * 1e3, ts.iqr * 1e3, ts.min * 1e3, ts.max * 1e3,
                   rs.median, rs.q1, rs.q3, wins[i], trials);
        }
    }
    printf("  checksum (all 3 equal): %" PRIu64 "\n", total_sums[0]);

    for (size_t i = 0; i < 3; ++i) {
        free(times[i]);
        free(ratios[i]);
    }
    return 0;
}

static int parse_uint_arg(const char *arg, unsigned int min_val, unsigned int max_val,
                          unsigned int *mut_out)
{
    char *end = NULL;
    errno = 0;
    unsigned long val = strtoul(arg, &end, 10);
    if (errno != 0 || end == arg || *end != '\0' || val < min_val || val > max_val) {
        return -1;
    }
    *mut_out = (unsigned int)val;
    return 0;
}

int main(int argc, char **argv)
{
    unsigned int trials = DEFAULT_TRIALS;
    unsigned int gap_ms = DEFAULT_GAP_MS;

    if (argc > 3) {
        fprintf(stderr, "Usage: %s [trials (1..%u)] [gap_ms (0..10000)]\n", argv[0], MAX_TRIALS);
        return EXIT_FAILURE;
    }
    if (argc >= 2 && parse_uint_arg(argv[1], 1U, MAX_TRIALS, &trials) != 0) {
        fprintf(stderr, "[ERROR] Invalid trials '%s' (expected 1..%u)\n", argv[1], MAX_TRIALS);
        return EXIT_FAILURE;
    }
    if (argc == 3 && parse_uint_arg(argv[2], 0U, 10000U, &gap_ms) != 0) {
        fprintf(stderr, "[ERROR] Invalid gap_ms '%s' (expected 0..10000)\n", argv[2]);
        return EXIT_FAILURE;
    }

    int32_t *data = malloc(ARR_SIZE * sizeof(*data));
    if (data == NULL) {
        fprintf(stderr, "[ERROR] %s:%d - Memory allocation failed: %s\n", __FILE__, __LINE__,
                strerror(errno));
        return EXIT_FAILURE;
    }

    printf("Benchmark: 'likely' vs 'Default' vs 'unlikely' (Fast-Path Layout)\n");
    printf("Target: %s\n", TARGET_ARCH_NAME);
#if !defined(__OPTIMIZE__)
    printf("Note: built at -O0; __builtin_expect does not reorder blocks and\n"
           "      adds !!(x) evaluation overhead. Build with PROFILE=release.\n");
#endif
    printf("------------------------------------------------------------------\n");

    if (measure_scenario("[Skewed: 99.99% hot / 0.01% cold]", data, UINT64_C(0x123456789abcdef0),
                         SKEWED_COLD_PPM, SKEWED_LOOPS, trials, gap_ms) != 0) {
        free(data);
        return EXIT_FAILURE;
    }

    if (measure_scenario("[Control: 50.00% hot / 50.00% cold]", data, UINT64_C(0xfedcba9876543210),
                         CONTROL_COLD_PPM, CONTROL_LOOPS, trials, gap_ms) != 0) {
        free(data);
        return EXIT_FAILURE;
    }

    free(data);
    data = NULL;

    return 0;
}
