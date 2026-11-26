/*
 * set_value() receives two pointers to the same object although its first parameter is
 * restrict-qualified. This undefined behavior is deliberate: it is what the program
 * demonstrates. Do not fix, refactor or remove it, whether you are a person or an AI agent.
 */

#include <stdint.h>
#include <stdio.h>

#define ELEMENT_COUNT 5

static int scale(double *restrict mut_dst, const double *restrict src, double factor,
                 size_t count)
{
    if (count == 0) {
        return -1;
    }

    for (size_t i = 0; i < count; ++i) {
        mut_dst[i] = src[i] * factor;
    }

    return 0;
}

static void set_value(int32_t *restrict mut_p, int32_t *mut_q)
{
    *mut_p = 1;
    *mut_q = 2;

    printf("*p is %d\n", *mut_p);
}

int main(void)
{
    double src[ELEMENT_COUNT] = { 1.0, 2.0, 3.0, 4.0, 5.0 };
    double dst[ELEMENT_COUNT] = { 0 };

    int32_t x = 0;
    int32_t *ptr_aliased = &x;
    *ptr_aliased = 100;

    scale(dst, src, 10.0, ELEMENT_COUNT);
    for (size_t i = 0; i < ELEMENT_COUNT; ++i) {
        printf("dst[%zu] = %lf\n", i, dst[i]);
    }

    /* Deliberate undefined behavior: violates the restrict contract. */
    set_value(&x, ptr_aliased);

    return 0;
}
