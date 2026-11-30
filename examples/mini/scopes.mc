// Nested blocks: the inner x is a different variable from the outer x
int x = 1;
{
    int x = 2;
    print x;        // prints the inner x (x#2 in the TAC)
}
print x;            // prints the outer x
