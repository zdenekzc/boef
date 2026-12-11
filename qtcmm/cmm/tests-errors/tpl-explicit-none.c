// error: No function template matches explicit instantiation of sq
/* explicitni instance bez odpovidajiciho vzoru (g++: template-id 'sq<>' does not match any template declaration) */
template <class T> T sq (T x) { return x * x; }
template long sq (long, long);
int main () { return 0; }
