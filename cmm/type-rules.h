/* type-rules.h - pravidla typu vyrazu na jednom miste: povyseni, spolecny typ, typ
   binarni a unarni operace, typ literalu, vypocet celociselne operace jako v C.
   Popis stejnych pravidel: cmm/cmm.cdl (zatim se necte - az bude cmm ustaleny, mohou
   se tyto funkce ridit tabulkami z .cdl; zbytek prekladace se pta jen jich). */

#ifndef TYPE_RULES_H
#define TYPE_RULES_H

#include "comp.h"

OPEN_NAMESPACE

/* jmena typu: celociselny typ (char, short, int, long, bool, vycet) - sirka v bitech
   a bez znamenka (bool je bez znamenka); false - neni cele cislo */
bool int_type_info (CmmType * type, int & bits, bool & uns);

/* int, unsigned, long, unsigned long (sdileny uzel typu) */
CmmSimpleType * int_type (bool uns, bool lng);

/* povyseni: char, short, bool, vycet => int; int, long beze zmeny (nullptr - neni cele cislo) */
CmmType * promoted_int (CmmType * type);

/* spolecny typ dvou celociselnych operandu (cmm.cdl: pravidla '@') */
CmmType * common_int (CmmType * a, CmmType * b);

/* typ celociselne binarni operace + - * / % & | ^ << >> (nullptr - operand neni cele cislo) */
CmmType * binary_int_type (CmmKind kind, CmmType * left, CmmType * right);

/* typ unarni operace -x, ~x, +x s celociselnym operandem */
CmmType * unary_int_type (CmmType * operand);

/* + - * / s realnym operandem: double, jinak float (nullptr - zadny operand neni realny) */
CmmType * binary_real_type (CmmType * left, CmmType * right);

/* typ celociselneho literalu jako v C (pripona u / l, jinak podle hodnoty) */
CmmType * int_literal_type (string text);

/* vypocet jako v C: operace celych cisel (konstanty, interpret basic), vysledek v rozsahu
   typu result; wide (--wide-int) - 64bitove bez orezani; false - deleni nulou nebo
   nepodporovany operator */
bool c_int_op (CmmKind kind, long long a, long long c, CmmType * ltype, CmmType * rtype, CmmType * result,
               bool wide, long long & v);
long long c_int_unary (CmmKind kind, long long a, CmmType * type, bool wide);

/* hodnota v rozsahu typu (registr, nacteni z pameti): int znamenkove, unsigned nulami */
long long c_int_fit (long long v, CmmType * type);

CLOSE_NAMESPACE

#endif // TYPE_RULES_H
