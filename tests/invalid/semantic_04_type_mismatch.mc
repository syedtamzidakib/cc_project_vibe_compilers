// Semantic error: initial value of the wrong type (example from Section 4.5 of the manual)
bool b = 5 + 3.2;
int n = 2.5;
float f = true;
int ok = 3;
if (ok) {
    print ok;
}
while (ok + 1) {
    ok = 0;
}
