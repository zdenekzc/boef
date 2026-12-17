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

#include "navigationcontext.h"

#include <QtGui/QTextDocument>

// #include <klocale.h>
#include <klocalizedstring.h>

#include <language/duchain/functiondefinition.h>
#include <language/duchain/namespacealiasdeclaration.h>
#include <language/duchain/forwarddeclaration.h>
#include <language/duchain/duchainutils.h>
#include <language/duchain/types/typepointer.h>
#include <language/duchain/aliasdeclaration.h>

namespace Pascal
{

/* --------------------------------------------------------------------- */

PascalNavigationContext::PascalNavigationContext (KDevelop::DeclarationPointer decl,
                                                            KDevelop::TopDUContextPointer topContext,
                                                            AbstractNavigationContext* previousContext)
   : AbstractDeclarationNavigationContext (decl, topContext, previousContext)
{
}

void PascalNavigationContext::htmlIdentifiedType (KDevelop::AbstractType::Ptr type,
                                                       const KDevelop::IdentifiedType* idType)
{
   KDevelop::AbstractDeclarationNavigationContext::htmlIdentifiedType(type, idType);
}

QString PascalNavigationContext::html (bool shorten)
{
   return KDevelop::AbstractDeclarationNavigationContext::html(shorten);
}

/* --------------------------------------------------------------------- */

} // end of namespace
