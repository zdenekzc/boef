/* header of the "library" of inline-own.cc (the directory is given as -isystem; compiled by g++) */
class Base
{
public:
   Base ();
   virtual ~Base ();
   virtual int value () const;
};

int use (Base * b);   /* b->value (), delete b */
