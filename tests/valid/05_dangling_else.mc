// Single statements as bodies (no braces), else-if chain, and the dangling else:
// the else belongs to the nearest if.
int n = 15;
int grade;

if (n > 10)
    if (n > 20)
        grade = 3;
    else
        grade = 2;

if (n % 2 == 0)
    print 0;
else if (n % 3 == 0)
    print 3;
else
    print 1;

while (n > 0)
    n = n - 4;
print n;
print grade;
