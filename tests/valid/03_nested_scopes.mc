/* Nested blocks, shadowing and if / if-else / while.
   The inner x shadows the global x. */
int x = 1;
int total = 0;
float average;
bool done = false;

{
    int x = 100;          // different variable: x#2 in the TAC
    total = total + x;
    {
        int y = x * 2;
        print y;
    }
}

while (!done) {
    total = total + x;
    x = x + 1;
    if (x > 5) {
        done = true;
    }
}

if (total >= 100 && x != 0 || false) {
    average = total / 2.0;
    print average;
} else
    print total;

print x;
