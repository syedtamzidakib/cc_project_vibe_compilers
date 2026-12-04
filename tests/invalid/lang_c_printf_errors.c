// C-specific semantic errors: the printf format must match the value
int a = 5;
float f = 1.5;
printf("%d\n", f);
printf("%f\n", a);
printf("%d %d\n", a);
printf("value: %d\n");
