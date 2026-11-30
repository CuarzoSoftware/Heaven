#ifndef HNMENU_H
#define HNMENU_H

#include <CZ/Heaven/Client/HNObject.h>
#include <CZ/Heaven/Client/HNWithParent.h>
#include <CZ/Heaven/Client/HNWithChildren.h>
#include <CZ/Heaven/Client/HNWithTitle.h>
#include <CZ/Heaven/Client/HNWithIcon.h>
#include <CZ/Heaven/Client/HNWithEnabled.h>
#include <CZ/Heaven/Client/HNWithVisible.h>
#include <CZ/Core/CZSignal.h>

/**
 * @brief Menu created by a client.
 *
 * A menu can be nested inside a topbar or another menu and can host child
 * objects (menus, actions, toggles and dividers). It exposes a title, icon and
 * enabled state; menus do not carry a keyboard shortcut.
 *
 * The bar tells when the menu is about to be shown (onAboutToShow) and when it
 * is closed (onClosed), so its content can be built or refreshed only when
 * needed (e.g. a "recent files" or "window" list).
 */
class CZ::HNClientAPI::HNMenu :
    public HNObject,
    public HNWithTitle,
    public HNWithIcon,
    public HNWithEnabled,
    public HNWithVisible,
    public HNWithParent,
    public HNWithChildren
{
public:
    /**
     * @brief Creates a new menu and applies the given initial properties.
     *
     * @param title    Initial title.
     * @param icon     Initial icon name.
     * @param enabled  Initial enabled state.
     * @param parent   Object to attach this menu to (must implement HNWithChildren), or nullptr.
     * @return Shared pointer to the new menu, or nullptr on failure.
     */
    static std::shared_ptr<HNMenu> Make(
        const std::string &title = "",
        const std::string &icon = "",
        bool enabled = true,
        HNObject *parent = nullptr) noexcept;

    /**
     * @brief Emitted right before the bar shows the menu (opened from the topbar or as a submenu).
     *
     * Changes made from this signal (adding/removing items, updating properties) are committed
     * automatically right after it's emitted, and the bar waits for them before showing the menu
     * (up to a short timeout), so the menu never flickers from its old to its new content.
     *
     * Keep handlers fast: the bar is waiting.
     *
     * @param menu This menu.
     */
    CZSignal<HNMenu*> onAboutToShow;

    /**
     * @brief Emitted when the bar closes the menu (after the action that closed it, if any, was
     *        clicked).
     *
     * @param menu This menu.
     */
    CZSignal<HNMenu*> onClosed;

private:
    HNMenu(std::shared_ptr<HNClient> client, UInt32 id) noexcept :
        HNObject(client, id, Type::Menu) {}
};

#endif // HNMENU_H
