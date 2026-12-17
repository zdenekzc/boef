/*
   Copyright 2007 David Nolden <david.nolden.kdevelop@art-master.de>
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
#ifndef PASCAL_NAVIGATION_CONTEXT_H
#define PASCAL_NAVIGATION_CONTEXT_H

#include <language/duchain/navigation/abstractdeclarationnavigationcontext.h>
#include <language/duchain/types/abstracttype.h>

namespace Pascal
{

/* --------------------------------------------------------------------- */

class PascalNavigationContext : public KDevelop::AbstractDeclarationNavigationContext
{
   public:
      PascalNavigationContext (KDevelop::DeclarationPointer decl,
                                    KDevelop::TopDUContextPointer topContext,
                                    KDevelop::AbstractNavigationContext* previousContext = 0);

   protected:
      QString html (bool shorten = false);
      virtual void htmlIdentifiedType (KDevelop::AbstractType::Ptr type, const KDevelop::IdentifiedType* idType);
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif
