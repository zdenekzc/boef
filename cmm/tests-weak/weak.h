/* weak.h: metoda sablony definovana mimo tridu v obou jednotkach (weak-a.c, weak-b.c) - instance
   slaby symbol (do 2026-12-24 bez --weak-instances jen v souboru); drive "multiple definition" */
template <class T> class Cnt
{
public:
   T v;
   int id ();
};
template <class T> int Cnt <T>::id () { return 7; }
