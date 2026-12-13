#include "sys/static-template.h"

template <>
int B <int>::f (int * p)
{
   * p = 1;
   return 1;
}

template <>
int B <int>::g (int * p)
{
   * p = 2;
   return 2;
}

// Emit the inline definition into this object too.
int (* volatile use_static_template_g) (int *) = & B <int>::g;
