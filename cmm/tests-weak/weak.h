/* weak.h: metoda sablony definovana mimo tridu v obou jednotkach (weak-a.c, weak-b.c) - instance
   jen v souboru (bez --weak-instances), jinak slaby symbol; drive "multiple definition" */
template <class T> class Cnt
{
public:
   T v;
   int id ();
};
template <class T> int Cnt <T>::id () { return 7; }
