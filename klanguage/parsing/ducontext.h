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

#ifndef EASY_DUCONTEXT_H
#define EASY_DUCONTEXT_H

#include <QString>
#include <language/duchain/ducontext.h>
class QWidget;

namespace KDevelop
{
   class Declaration;
   class TopDUContext;
}

namespace Easy
{

/**
 * This is a du-context template that wraps the language specific logic around existing DUContext-derived classes.
 * In practice this means DUContext and TopDUContext.
 * */
template<class BaseContext>
class EasyDUContext : public BaseContext
{
public:
    template<class Data>
    EasyDUContext(Data& data) : BaseContext(data) { }

    ///Parameters will be reached to the base-class
    template <class Param1, class Param2>
    EasyDUContext (const Param1& p1, const Param2& p2, bool isInstantiationContext) : BaseContext(p1, p2, isInstantiationContext) {
        static_cast<KDevelop::DUChainBase*>(this)->d_func_dynamic()->setClassId(this);
    }

    ///Both parameters will be reached to the base-class. This fits TopDUContext.
    template <class Param1, class Param2, class Param3>
    EasyDUContext (const Param1& p1, const Param2& p2, const Param3& p3) : BaseContext(p1, p2, p3) {
        static_cast<KDevelop::DUChainBase*>(this)->d_func_dynamic()->setClassId(this);
    }

    template <class Param1, class Param2>
    EasyDUContext (const Param1& p1, const Param2& p2) : BaseContext(p1, p2) {
        static_cast<KDevelop::DUChainBase*>(this)->d_func_dynamic()->setClassId(this);
    }

    virtual QWidget* createNavigationWidget (KDevelop::Declaration* decl, KDevelop::TopDUContext* topContext, const QString& htmlPrefix, const QString& htmlSuffix) const;

    enum
    {
        Identity = BaseContext::Identity + 94 // !? must be unique
    };

    // bool isAnonymous() const { return false; } // !?
};

typedef EasyDUContext<KDevelop::TopDUContext> EasyTopDUContext;
typedef EasyDUContext<KDevelop::DUContext> EasyNormalDUContext;

// either use EasyDUContext<KDevelop::TopDUContext> or use EasyTopDUContext
// do not use both forms otherwise navigation widget is not displayed
// verify same form is used inside ducontext.cc and inside declarationbuilder.cc

}
#endif
