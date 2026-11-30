#ifndef HNWITHSHORTCUT_H
#define HNWITHSHORTCUT_H

#include <CZ/Heaven/Heaven.h>
#include <CZ/Heaven/HNShortcut.h>

/**
 * @brief Mixin interface for objects that expose a keyboard shortcut.
 *
 * The shortcut is structured data (modifiers + XKB keysym): render it with
 * HNShortcut::toSymbols() / toString() or in any other style.
 */
class CZ::HNBarAPI::HNWithShortcut
{
public:
    /**
     * @brief Returns the current keyboard shortcut of the object.
     *
     * @return Const reference to the shortcut (empty() if none).
     */
    const HNShortcut &shortcut() const noexcept { return m_shortcut; }

    /**
     * @brief Virtual destructor.
     *
     * Declared virtual so this mixin is polymorphic, enabling safe
     * cross-casts (via dynamic_cast) between the different base subobjects
     * of a concrete object.
     */
    virtual ~HNWithShortcut() noexcept = default;

protected:
    friend class HNClient;
    HNShortcut m_shortcut;
};

#endif // HNWITHSHORTCUT_H
