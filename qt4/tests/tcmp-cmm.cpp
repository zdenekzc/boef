#include "tcmp.h"
int cmp_init (QStyleOptionMenuItem * option, const QAction * action, const CmpPriv * d, bool enabled, bool focus, const QRect & r)
{
    if (!option || !action)
        return -1;
    option->state = QStyle::State_None;
    if (enabled && action->isEnabled())
        option->state |= QStyle::State_Enabled;
    else
        option->palette.setCurrentColorGroup(QPalette::Disabled);
    if (d->currentAction && d->currentAction == action) {
        option->state |= QStyle::State_Selected;
        if (d->popupState && !d->closePopupMode)
            option->state |= QStyle::State_Sunken;
    }
    if (focus || d->currentAction)
        option->state |= QStyle::State_HasFocus;
    option->menuRect = r;
    option->menuItemType = QStyleOptionMenuItem::Normal;
    option->checkType = QStyleOptionMenuItem::NotCheckable;
    option->text = action->text();
    option->icon = action->icon();
    return int (option->state);
}
// the same comparisons one by one
int cmp_bits (QStyleOptionMenuItem * option, const QAction * action, const CmpPriv * d, bool enabled, bool focus, const QRect & r)
{
    int res = 0;
    if (d->currentAction) res |= 1;
    if (d->currentAction == action) res |= 2;
    if (d->currentAction && d->currentAction == action) res |= 4;
    if (d->popupState && !d->closePopupMode) res |= 8;
    if (focus || d->currentAction) res |= 16;
    if (action == d->currentAction) res |= 32;
    if (d->currentAction != action) res |= 64;
    return res;
}
// a pointer to a class for a parameter that is a pointer to its second base (QLayout * for
// QLayoutItem * of a function of the source - removeWidgetRecursively of qlayout.cpp)
static int cmp_item (QLayoutItem * li, QLayout * expect)
{
    if (li == 0) return 5;
    QLayout * lay = li->layout ();
    return lay == expect ? 1 : 0;
}
int cmp_layout (QLayout * l, QLayout * inner)
{
    return cmp_item (l, l) + 10 * cmp_item (inner, inner) + 100 * cmp_item (0, l) + 1000 * cmp_item (l, inner);
}
