#ifndef HNMENU_H
#define HNMENU_H

#include <CZ/Heaven/Bar/HNObject.h>
#include <CZ/Heaven/Bar/HNWithTitle.h>
#include <CZ/Heaven/Bar/HNWithIcon.h>
#include <CZ/Heaven/Bar/HNWithParent.h>
#include <CZ/Heaven/Bar/HNWithChildren.h>
#include <CZ/Heaven/Bar/HNWithEnabled.h>
#include <CZ/Heaven/Bar/HNWithVisible.h>
#include <functional>

/**
 * @brief Menu displayed in the bar.
 *
 * A menu can be nested inside a topbar or another menu and can host child
 * objects. It exposes a title, icon and enabled state. Menus do not carry a
 * keyboard shortcut.
 */
class CZ::HNBarAPI::HNMenu :
    public HNObject,
    public HNWithTitle,
    public HNWithIcon,
    public HNWithParent,
    public HNWithChildren,
    public HNWithEnabled,
    public HNWithVisible
{
public:
    /**
     * @brief Tells the client that the menu is about to be shown, so it can update it first.
     *
     * Call it right before showing the menu (from the topbar or as a submenu). The client may add,
     * remove or change items in response; @p onReady runs once those changes have been applied
     * (the client's reply arrives after its commit), or after @p timeoutMs if the client doesn't
     * answer in time (or is gone), so a hung client can't block the bar. Show the menu from it.
     *
     * @p onReady always runs exactly once, possibly after this menu was destroyed: don't capture
     * raw pointers to it (use a CZWeak).
     *
     * @param onReady   Called when the menu can be shown (nullptr: just notify).
     * @param timeoutMs Longest wait for the client.
     */
    void aboutToShow(std::function<void()> onReady = nullptr, UInt32 timeoutMs = DefaultAboutToShowTimeoutMs) noexcept;

    /**
     * @brief Tells the client that the menu was closed (every aboutToShow() should be paired with it).
     */
    void closed() noexcept;

    /// Default timeout of aboutToShow().
    static constexpr UInt32 DefaultAboutToShowTimeoutMs { 150 };

private:
    friend class HNClient;
    HNMenu(UInt32 id) noexcept :
        HNObject(id, Menu) {}
};

#endif // HNMENU_H
