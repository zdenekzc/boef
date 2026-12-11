// error: Range for is supported only for a variable of type Sequence
int main () { int a [3] = { 1, 2, 3 }; int s = 0; for (int x : a) s += x; return s; }
