#ifndef HNDIVIDER_H
#define HNDIVIDER_H

#include <CZ/Heaven/Bar/HNObject.h>
#include <CZ/Heaven/Bar/HNWithTitle.h>
#include <CZ/Heaven/Bar/HNWithParent.h>
#include <CZ/Heaven/Bar/HNWithVisible.h>

/**
 * @brief Non-interactive separator displayed in the bar.
 *
 * A divider can optionally carry a title, which the bar may render as a
 * section label.
 */
class CZ::HNBarAPI::HNDivider :
    public HNObject,
    public HNWithTitle,
    public HNWithVisible,
    public HNWithParent
{
private:
    friend class HNClient;
    HNDivider(UInt32 id) noexcept :
        HNObject(id, Divider) {}
};

#endif // HNDIVIDER_H
