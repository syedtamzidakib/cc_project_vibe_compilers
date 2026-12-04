// Java semantic errors: conditions must be boolean, no int <-> boolean mixing
int x = 5;
boolean done = 0;
if (x) {
    System.out.println("x is set");
}
x = done;
