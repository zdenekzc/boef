// table.h - declarations for table.cc
enum ErrTyp { NoErr, ObjFault, Bug };
typedef enum ErrTyp ErrTyp;
void Abort (ErrTyp msg);
typedef struct { int k; char n [10 + 1]; } KeyRec;
extern const KeyRec KeyTable [3 + 1];
