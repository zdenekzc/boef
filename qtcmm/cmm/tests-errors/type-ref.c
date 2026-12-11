// error: Incompatible argument 1 of inc: parameter x: a variable is required (reference)
void inc (int & x) { x ++; }
int main () { inc (1 + 2); return 0; }
