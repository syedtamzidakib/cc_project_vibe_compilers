// Semantic error: declaring the same name twice in the same scope.
// (Declaring x again inside a NEW block is allowed - that is shadowing.)
int x;
float y;
bool x;
{
    int x;        // allowed: new scope
    int y;        // allowed: new scope
    float y;      // error: y already declared in this block
}
