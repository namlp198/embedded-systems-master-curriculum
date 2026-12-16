#include <stdio.h>

#define N 10
#define SQUARE(x) ((x) * (x))

/* Chú thích này có còn trong sum.i không? */
static int sum_squares(int n)
{
    int total = 0;
    for (int i = 1; i <= n; i++) {
        total += SQUARE(i);
    }
    return total;
}

int main(void)
{
    printf("sum = %d\n", sum_squares(N));
    return 0;
}
