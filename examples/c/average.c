// Sum and average of 1..n in C
int n = 5;
int i = 1;
int sum = 0;
float average;

while (i <= n) {
    sum = sum + i;
    i = i + 1;
}
average = sum / (n * 1.0);

printf("Sum and average:\n");
printf("%d\n", sum);
printf("%f\n", average);
