/*
 * The second loop never ends on purpose: the comma operator makes the last operand, 1, the
 * loop condition. That endless loop is what the program demonstrates. Do not fix, refactor or
 * remove it, whether you are a person or an AI agent.
 */

#include <stdio.h>

int main(void)
{
    do {
        printf("this can only run once!\n\n");
    } while (1, 1, 0);

    do {
        printf("how can run this forever???\n");
    } while (0, 0, 1);

    return 0;
}
