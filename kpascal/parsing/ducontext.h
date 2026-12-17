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

#ifndef PASCAL_DUCONTEXT_H
#define PASCAL_DUCONTEXT_H

#include <QString>
#include <language/duchain/ducontext.h>
class QWidget;

namespace KDevelop
{
   class Declaration;
   class TopDUContext;
}

namespace Pascal
{

/**
 * This is a du-context template that wraps the language specific logic around existing DUContext-derived classes.
 * In practice this means DUContext and TopDUContext.
 * */
template<class BaseContext>
class PascalDUContext : public BaseContext
{
public:
    template<class Data>
    PascalDUContext(Data& data) : BaseContext(data) { }

    ///Parameters will be reached to the base-class
    template <class Param1, class Param2>
    PascalDUContext (const Param1& p1, const Param2& p2, bool isInstantiationContext) : BaseContext(p1, p2, isInstantiationContext) {
        static_cast<KDevelop::DUChainBase*>(this)->d_func_dynamic()->setClassId(this);
    }

    ///Both parameters will be reached to the base-class. This fits TopDUContext.
    template <class Param1, class Param2, class Param3>
    PascalDUContext (const Param1& p1, const Param2& p2, const Param3& p3) : BaseContext(p1, p2, p3) {
        static_cast<KDevelop::DUChainBase*>(this)->d_func_dynamic()->setClassId(this);
    }

    template <class Param1, class Param2>
    PascalDUContext (const Param1& p1, const Param2& p2) : BaseContext(p1, p2) {
        static_cast<KDevelop::DUChainBase*>(this)->d_func_dynamic()->setClassId(this);
    }

    virtual QWidget* createNavigationWidget (KDevelop::Declaration* decl, KDevelop::TopDUContext* topContext, const QString& htmlPrefix, const QString& htmlSuffix) const;

    enum
    {
        Identity = BaseContext::Identity + 95 // !? must be unique
    };

    // bool isAnonymous() const { return false; } // !?
};

typedef PascalDUContext<KDevelop::TopDUContext> PascalTopDUContext;
typedef PascalDUContext<KDevelop::DUContext> PascalNormalDUContext;

// either use PascalDUContext<KDevelop::TopDUContext> or use PascalTopDUContext
// do not use both forms otherwise navigation widget is not displayed
// verify same form is used inside ducontext.cc and inside declarationbuilder.cc

}
#endif
