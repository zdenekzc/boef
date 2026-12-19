/* a part of include-c.cc kept in a file of C of its own (harfbuzz.c: #include "harfbuzz-gsub.c") */
int part_add (int a) { return a + 1; }
static int part_twice (int a) { return a * 2; }
int part_both (int a) { return part_twice (part_add (a)); }
