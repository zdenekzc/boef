// static data members of a class defined in a header (const int QXmlStreamReader_Table::lhs [] =
// { ... }; of qxmlstream_p.h, included by one source): their data are in the unit
struct Table3
{
    static const int lhs [];
    static const char * const spell [];
    static int count;
};
const int Table3::lhs [] = { 5, 6, 7 };
const char * const Table3::spell [] = { "a", "bc" };
int Table3::count = 2;
