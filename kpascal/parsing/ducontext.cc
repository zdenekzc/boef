/*
   Copyright 2008 Niko Sams <niko.sams@gmail.com>

   This library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Library General Public
   License version 2 as published by the Free Software Foundation.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Library General Public License for more details.

   You should have received a copy of the GNU Library General Public License
   along with this library; see the file COPYING.LIB.  If not, write to
   the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
   Boston, MA 02110-1301, USA.
*/

#include "ducontext.h"

#include <language/duchain/topducontext.h>
#include <language/duchain/duchainregister.h>
#include <language/duchain/topducontextdata.h>

#include "navigation/navigationwidget.h"
#include <language/util/includeitem.h>

namespace Pascal
{

REGISTER_DUCHAIN_ITEM_WITH_DATA (PascalTopDUContext, KDevelop::TopDUContextData);
REGISTER_DUCHAIN_ITEM_WITH_DATA (PascalNormalDUContext, KDevelop::DUContextData);
// important otherwise KDevelop crashes when storing context(s) to file

template < >
QWidget* PascalTopDUContext::createNavigationWidget (KDevelop::Declaration * decl,
                                                   KDevelop::TopDUContext * topContext,
                                                   const QString& htmlPrefix,
                                                   const QString& htmlSuffix) const
{
   #ifdef NAVIGATION
      if (decl == 0)
      {
          return 0;
      }
      else
      {
         return new PascalNavigationWidget (KDevelop::DeclarationPointer (decl),
                                      KDevelop::TopDUContextPointer (topContext ? topContext : this->topContext()),
                                      htmlPrefix,
                                      htmlSuffix);
      }
   #else
        return 0;
   #endif
}

template < >
QWidget* PascalNormalDUContext::createNavigationWidget (KDevelop::Declaration* decl,
                                                      KDevelop::TopDUContext* topContext,
                                                      const QString& htmlPrefix,
                                                      const QString& htmlSuffix) const
{
   #ifdef NAVIGATION
      if (decl == 0)
      {
         if (owner ())
            return new PascalNavigationWidget (KDevelop::DeclarationPointer (owner ()),
                                         KDevelop::TopDUContextPointer(topContext ? topContext : this->topContext()),
                                         htmlPrefix,
                                         htmlSuffix);
         else
            return 0;
      }
      else
      {
         return new PascalNavigationWidget (KDevelop::DeclarationPointer(decl),
                                      KDevelop::TopDUContextPointer(topContext ? topContext : this->topContext()),
                                      htmlPrefix,
                                      htmlSuffix);
      }
   #else
      return 0;
   #endif
}

} // end of namespace
