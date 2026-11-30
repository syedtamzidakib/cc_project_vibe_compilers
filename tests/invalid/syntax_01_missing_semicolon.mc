// Syntax error: missing semicolon, then parsing recovers and finds a second error
int x;
int y;
x = 10
y = 20;
print x;
y = (x + ;
print y;
