#ifndef HNWITHSHORTCUT_H
#define HNWITHSHORTCUT_H

#include <CZ/Heaven/Heaven.h>
#include <CZ/Heaven/HNShortcut.h>

/**
 * @brief Mixin interface for client objects that expose a keyboard shortcut.
 *
 * The shortcut is only shown by the bar: the client itself must handle the key combination (the
 * bar doesn't send clicks for shortcuts).
 */
class CZ::HNClientAPI::HNWithShortcut
{
public:
    /**
     * @brief Returns the current keyboard shortcut.
     *
     * @return Const reference to the shortcut (empty() if none).
     */
    const HNShortcut &shortcut() const noexcept { return m_shortcut; }

    /**
     * @brief Updates the shortcut and notifies the bar.
     *
     * If the new shortcut equals the current one, nothing is sent. Otherwise the
     * change is queued and delivered to the bar on the next commit().
     *
     * Strings are accepted too ("Ctrl+Shift+N", "⇧⌘N", see HNShortcut::FromString()).
     *
     * @param shortcut New shortcut (an empty one removes it).
     */
    void setShortcut(const HNShortcut &shortcut) noexcept;

    /// Virtual destructor (makes the mixin polymorphic for safe cross-casts).
    virtual ~HNWithShortcut() noexcept = default;

protected:
    friend class HNClient;
    HNShortcut m_shortcut;
};

#endif // HNWITHSHORTCUT_H
