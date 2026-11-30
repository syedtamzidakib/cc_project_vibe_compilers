/*
 * A larger program that uses every feature of the language:
 * all three types, declarations with and without initial values,
 * nested blocks, if / if-else / while, all operators, print.
 */
int n = 6;
int factorial = 1;
int i = 1;
int even_sum = 0;
float mean;
bool found = false;

// factorial of n
while (i <= n) {
    factorial = factorial * i;
    i = i + 1;
}
print factorial;

// sum of the even numbers from 1 to n, and check if any number is divisible by 5
i = 1;
while (i <= n && !found) {
    if (i % 2 == 0) {
        even_sum = even_sum + i;
    }
    if (i % 5 == 0) {
        found = true;
    }
    i = i + 1;
}
print even_sum;
print found;

// average of the even numbers (int / float mixing)
{
    int count = n / 2;
    if (count != 0) {
        mean = even_sum / (count * 1.0);
    } else {
        mean = 0.0;
    }
    print mean;
}

// countdown with a nested loop
{
    int row = 3;
    while (row > 0) {
        int col = row;
        while (col > 0) {
            print col;
            col = col - 1;
        }
        row = row - 1;
    }
}
