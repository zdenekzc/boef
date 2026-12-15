#include "sourcepatterns.h"

#include <QString>
#include <cstdio>

namespace {

int failures = 0;

void check (const char * name, const QString & path, const QStringList & patterns, bool expected)
{
   const bool actual = Easy::matchCmmSourcePatterns (path, patterns);
   if (actual == expected)
   {
      std::printf ("  %-28s OK\n", name);
      return;
   }

   std::fprintf (stderr, "  %-28s FAIL: %s / %s => %d, expected %d\n",
                 name, qPrintable (path), qPrintable (patterns.join (';')),
                 int (actual), int (expected));
   ++ failures;
}

} // namespace

int main ()
{
   using Easy::matchCmmSourcePatterns;

   check ("empty", "src/a.cc", {}, false);
   check ("basename recursive", "src/a.cc", {"*.cc"}, true);
   check ("basename other", "src/a.h", {"*.cc"}, false);
   check ("root glob", "a.cc", {"**/*.cc"}, true);
   check ("recursive glob", "src/deep/a.cc", {"**/*.cc"}, true);
   check ("direct directory", "src/a.cc", {"src/*.cc"}, true);
   check ("nested not direct", "src/deep/a.cc", {"src/*.cc"}, false);
   check ("directory prefix", "src/deep/a.cc", {"src/"}, true);
   check ("double star directory", "src/deep/a.cc", {"src/**/*.cc"}, true);
   check ("double star direct", "src/a.cc", {"src/**/*.cc"}, true);
   check ("question mark", "src/a1.cc", {"src/a?.cc"}, true);
   check ("question mark not slash", "src/a/b.cc", {"src/a?.cc"}, false);
   check ("exclude generated", "src/generated/a.cc", {"src/", "!src/generated/"}, false);
   check ("exclude other", "src/a.cc", {"src/", "!src/generated/"}, true);
   check ("specific include", "src/generated/keep.cc",
          {"src/", "!src/generated/", "src/generated/keep.cc"}, true);
   check ("specific exclude", "src/keep/a.cc",
          {"src/", "src/keep/", "!src/keep/private.cc"}, true);
   check ("exact exclude", "src/keep/private.cc",
          {"src/", "src/keep/", "!src/keep/private.cc"}, false);
   check ("tie exclude wins", "src/a.cc", {"src/*.cc", "!src/*.cc"}, false);
   check ("leading dot slash", "src/a.cc", {"./src/"}, true);
   check ("leading root slash", "src/a.cc", {"/src/"}, true);
   check ("outside project", "../a.cc", {"*.cc"}, false);
   check ("whitespace", "src/a.cc", {"  src/  ", "", "   "}, true);
   check ("literal brackets", "src/[a].cc", {"src/[a].cc"}, true);

   // Kontrola implicitniho false i bez pomocne funkce check.
   if (matchCmmSourcePatterns ("src/a.cc", {"!src/"}))
   {
      std::fprintf (stderr, "  exclude without include       FAIL\n");
      ++ failures;
   }
   else
   {
      std::printf ("  %-28s OK\n", "exclude without include");
   }

   if (failures == 0)
      std::printf ("== 24 OK, 0 FAIL\n");
   return failures == 0 ? 0 : 1;
}
