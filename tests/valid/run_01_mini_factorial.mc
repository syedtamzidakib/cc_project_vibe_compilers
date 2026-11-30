// test-run   (compile, then run and check the output)
// Computes 5! with a while loop and prints it
int n = 5;
int result = 1;
while (n > 1) {
    result = result * n;
    n = n - 1;
}
print result;
