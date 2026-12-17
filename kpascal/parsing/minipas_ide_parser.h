#ifndef MINIPAS_IDE_PARSER_H
#define MINIPAS_IDE_PARSER_H

#include "minipas_parser.hpp"

OPEN_NAMESPACE

class MiniPasIdeParser : public MiniPasParser
{
public:
   /* Klicova slova jsou case-insensitive, identifikatory zustavaji zachovane. */
   int keyword (string param);
};

CLOSE_NAMESPACE

#endif // MINIPAS_IDE_PARSER_H
