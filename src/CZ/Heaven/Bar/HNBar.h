#ifndef HNBAR_H
#define HNBAR_H

#include <CZ/Heaven/Heaven.h>
#include <CZ/Core/CZObject.h>
#include <CZ/Core/CZSignal.h>
#include <functional>
#include <memory>

/**
 * @brief Core class representing a bar application.
 *
 * A bar application is responsible for displaying and managing UI bars
 * associated with connected clients. It acts as a bridge between the
 * compositor and multiple clients:
 *
 * - The compositor notifies the bar about which client is currently active.
 * - Each client notifies the bar about which of its own bars is active.
 *
 * This class also exposes a set of signals to observe lifecycle changes,
 * client state updates, and object hierarchy updates.
 */
class CZ::HNBarAPI::HNBar : public CZObject
{
public:
    /**
     * @brief Retrieves the singleton bar instance, creating it if necessary.
     *
     * @return Shared pointer to the bar instance.
     */
    static std::shared_ptr<HNBar> GetOrMake() noexcept;

    /**
     * @brief Retrieves the existing bar instance.
     *
     * @return Shared pointer to the bar instance, or nullptr if not yet created.
     */
    static std::shared_ptr<HNBar> Get() noexcept;

    /**
     * @brief Returns the currently bound compositor.
     *
     * @return Pointer to the compositor, or nullptr if not yet bound.
     */
    HNCompositor *compositor() const noexcept { return m_compositor.get(); }

    const std::unordered_map<std::string, std::shared_ptr<HNClient>> &clients() const noexcept { return m_clients; }

    /**
     * @brief Returns the currently active client.
     *
     * The active client is determined by the compositor.
     *
     * @return Pointer to the active client, or nullptr if no client is active.
     */
    HNClient *activeClient() const noexcept { return m_activeClient; }

    /**
     * @brief Credentials of the active client, as reported by the compositor.
     *
     * These remain valid even when activeClient() is nullptr, i.e. when the active window belongs to
     * a native (non-Heaven) application the compositor identified only by pid/uid/gid. 0 means unset.
     */
    UInt32 activeClientPid() const noexcept { return m_activePid; }
    UInt32 activeClientUid() const noexcept { return m_activeUid; }
    UInt32 activeClientGid() const noexcept { return m_activeGid; }

    /**
     * @brief Application id of the active client, as reported by the compositor.
     *
     * Typically the xdg_toplevel app id of the active window (e.g. "org.gnome.TextEditor"), which
     * usually matches the basename of the app's .desktop file and, for D-Bus activatable apps, its
     * well-known bus name. Empty if unknown. Like the credentials, it remains valid when
     * activeClient() is nullptr.
     */
    const std::string &activeClientAppId() const noexcept { return m_activeAppId; }

    /**
     * @brief Human-readable application name of the active client, as reported by the compositor.
     *
     * Useful when the name can't be derived from the pid, e.g. X11 apps bridged through
     * xwayland-satellite, where every window belongs to the satellite process. Empty if unknown.
     */
    const std::string &activeClientAppName() const noexcept { return m_activeAppName; }

    /**
     * @brief Retrieves a client by its DBus identifier.
     *
     * @param id Null-terminated DBus identifier string.
     * @return Pointer to the client if found, otherwise nullptr.
     */
    HNClient *getClientById(const char *id) const noexcept;

    /**
     * @brief Asks the compositor to hide the active client's windows.
     *
     * Sent from the default app-title menu ("Hide <App>"). Handled by the compositor.
     */
    void hideActiveClient() noexcept;

    /**
     * @brief Asks the compositor to hide every client's windows except the active one.
     *
     * Sent from the default app-title menu ("Hide Others"). Handled by the compositor.
     */
    void hideOtherClients() noexcept;

    /**
     * @brief Asks the compositor to show (unhide) every client's windows.
     *
     * Sent from the default app-title menu ("Show All"). Handled by the compositor.
     */
    void showAllClients() noexcept;

    /// Asks the compositor to toggle the active client's minimized state.
    void toggleActiveClientMinimized() noexcept;
    /// Asks the compositor to toggle the active client's maximized state.
    void toggleActiveClientMaximized() noexcept;
    /// Asks the compositor to toggle the active client's fullscreen state.
    void toggleActiveClientFullscreen() noexcept;
    /// Asks the compositor to close the active client's window.
    void closeActiveClient() noexcept;

    /**
     * @brief Emitted when a compositor connection is established or lost.
     */
    CZSignal<HNBar*> onCompositorChanged;

    /**
     * @brief Emitted when the active client changes.
     *
     * @see activeClient()
     */
    CZSignal<HNBar*> onActiveClientChanged;

    /**
     * @brief Emitted when a new client is connected.
     */
    CZSignal<HNClient*> onClientCreated;

    /**
     * @brief Emitted when a client is disconnected.
     *
     * All objects belonging to the client are destroyed before this signal is emitted.
     */
    CZSignal<HNClient*> onClientDestroyed;

    /**
     * @brief Emitted when a client changes its application name.
     */
    CZSignal<HNClient*> onClientNameChanged;

    /**
     * @brief Emitted when a client's active top bar changes.
     *
     * Typically triggered when one of the client’s windows becomes active.
     *
     * @see HNClient::activeTopbar()
     */
    CZSignal<HNClient*> onClientTopbarChanged;

    /**
     * @brief Emitted when a client creates a new object.
     *
     * The object's role/type remains constant during its lifetime.
     */
    CZSignal<HNObject*> onObjectCreated;

    /**
     * @brief Emitted when a client object is destroyed.
     */
    CZSignal<HNObject*> onObjectDestroyed;

    /**
     * @brief Emitted when a client object’s title changes.
     *
     * Objects inheriting the HNWithTitle interface.
     */
    CZSignal<HNObject*> onObjectTitleChanged;

    /**
     * @brief Emitted when a client object’s parent changes.
     *
     * The object is appended to the end of the new parent’s children list.
     * This signal can also indicate that the object has been detached (no parent).
     *
     * Objects inheriting the HNWithIcon interface.
     */
    CZSignal<HNObject*> onObjectParentChanged;

    /**
     * @brief Emitted after an object is inserted before a sibling.
     *
     * This signal is triggered once @p obj has been inserted into the hierarchy,
     * immediately preceding @p sibling.
     *
     * @param obj
     *        The object being inserted.
     *
     * @param sibling
     *        The sibling before which @p obj is inserted.
     *        - If @p sibling belongs to a different parent, @p obj is reparented to match.
     *        - If @p sibling is nullptr, @p obj is appended to the end of its current parent's children list.
     *        - If @p obj has no parent and @p sibling is nullptr, the operation has no effect.
     */
    CZSignal<HNObject* /*obj*/, HNObject* /*sibling (nullable)*/> onObjectInsertedBefore;

    /**
     * @name Object property change signals
     * @{
     */

    /// Emitted when an object's icon changes (objects inheriting the HNWithIcon interface).
    CZSignal<HNObject*> onObjectIconChanged;

    /// Emitted when an object's icon flat flag changes (objects inheriting the HNWithIcon interface).
    CZSignal<HNObject*> onObjectIconFlatChanged;

    /// Emitted when an object's icon pixels change (objects inheriting the HNWithIcon interface).
    CZSignal<HNObject*> onObjectIconPixelsChanged;

    /// Emitted when an object's enabled state changes (objects inheriting the HNWithEnabled interface)
    CZSignal<HNObject*> onObjectEnabledChanged;

    /// Emitted when an object is shown or hidden by its client (objects inheriting the HNWithVisible interface).
    CZSignal<HNObject*> onObjectVisibleChanged;

    /// Emitted when an object's shortcut changes (objects inheriting the HNWithShortcut interface).
    CZSignal<HNObject*> onObjectShortcutChanged;

    /// Emitted when a toggle object's state changes (HNToggle::state(): off, on or mixed).
    CZSignal<HNToggle*> onToggleCheckedChanged;

    /// Emitted when a toggle object's style changes (HNToggle::style(): check mark or radio button).
    CZSignal<HNToggle*> onToggleStyleChanged;

    /** @} */

private:
    friend struct HNIface;
    friend class HNObject;
    friend class HNClient;
    friend class HNMenu;
    HNBar(std::shared_ptr<CZBus> bus) noexcept;
    void checkCompositor() noexcept;

    /// Sends an application-menu action (About/Settings/Quit) to a client over D-Bus.
    void sendAppMenuAction(const std::string &clientId, const char *method, const std::string &activationToken) noexcept;

    /// See HNMenu::aboutToShow(). @p onReady runs on the client's reply or after @p timeoutMs.
    void sendMenuAboutToShow(const std::string &clientId, UInt32 menuId, std::function<void()> onReady, UInt32 timeoutMs) noexcept;

    /// See HNMenu::closed().
    void sendMenuClosed(const std::string &clientId, UInt32 menuId) noexcept;
    /// Sends a window-management action (Hide/HideOthers/ShowAll) to the compositor over D-Bus.
    void sendWindowAction(const char *method) noexcept;

    /**
     * @brief Sends a click notification to a client over D-Bus.
     *
     * @param clientId D-Bus unique name of the target client.
     * @param objectId Identifier of the clicked object.
     * @param activationToken xdg-activation token ("" = none).
     */
    void sendObjectClicked(const std::string &clientId, UInt32 objectId, const std::string &activationToken) noexcept;
    std::shared_ptr<CZBus> m_bus;
    std::unique_ptr<HNCompositor> m_compositor;
    HNClient *m_activeClient {};
    std::string m_activeClientId;
    // Credentials for the active client, cached so they can be applied when the client registers.
    UInt32 m_activePid { 0 };
    UInt32 m_activeUid { 0 };
    UInt32 m_activeGid { 0 };
    std::string m_activeAppId;
    std::string m_activeAppName;
    std::unordered_map<std::string, std::shared_ptr<HNClient>> m_clients;
};

#endif // HNBAR_H
