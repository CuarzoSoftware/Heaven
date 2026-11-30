#include <CZ/Heaven/Bar/HNLog.h>
#include <CZ/Heaven/Bar/HNBar.h>
#include <CZ/Heaven/Bar/HNCompositor.h>
#include <CZ/Heaven/Bar/HNClient.h>
#include <CZ/Heaven/Bar/HNEvent.h>
#include <CZ/Core/CZBus.h>
#include <CZ/Core/CZTimer.h>
#include <systemd/sd-bus.h>
#include <cstring>

using namespace CZ::HNBarAPI;

static std::weak_ptr<HNBar> s_bar;

struct CZ::HNBarAPI::HNIface
{
    static int ClientDisconnected(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        const char *name;
        const char *old_owner;
        const char *new_owner;

        sd_bus_message_read(m, "sss", &name, &old_owner, &new_owner);

        if (old_owner[0] != '\0' && new_owner[0] == '\0')
        {
            auto *client { bar->getClientById(old_owner) };

            if (!client) return 0;

            HNLog(CZDebug, CZLN, "DBus <- NameOwnerChanged: client {} disconnected", old_owner);

            if (client == bar->m_activeClient)
            {
                // Keep the compositor-provided identity (pid, app id, name): the window may still be
                // mapped, and the bar can keep presenting it as an unregistered client.
                bar->m_activeClient = nullptr;
                bar->m_activeClientId = "";
                HNLog(CZDebug, CZLN, "Event onActiveClientChanged: active client cleared (disconnected)");
                bar->onActiveClientChanged.notify(bar.get());
            }

            for (auto it = client->m_objects.begin(); it != client->m_objects.end(); it++)
                client->m_events.push(std::make_unique<HNObjectDestroyedEvent>((*it).first));

            client->dispatch();
            HNLog(CZDebug, CZLN, "Event onClientDestroyed: {}", old_owner);
            bar->onClientDestroyed.notify(client);
            bar->m_clients.erase(old_owner);
        }

        return 0;
    }

    static int CompositorChanged(sd_bus_message *m, void */*userdata*/, sd_bus_error */*ret_error*/)
    {
        auto bar { s_bar.lock() };

        const char *name;
        const char *old_owner;
        const char *new_owner;

        int r = sd_bus_message_read(m, "sss", &name, &old_owner, &new_owner);

        if (r < 0)
            return r;

        if (old_owner[0] == '\0' && new_owner[0] != '\0')
        {
            HNLog(CZInfo, CZLN, "org.cuarzo.HeavenCompositor appeared");

            if (bar->m_compositor)
                bar->m_compositor->m_id = new_owner;
            else
            {
                bar->m_compositor = std::unique_ptr<HNCompositor>(new HNCompositor(new_owner));
                bar->onCompositorChanged.notify(bar.get());
            }

        }
        else if (old_owner[0] != '\0' && new_owner[0] == '\0')
        {
            HNLog(CZInfo, CZLN, "org.cuarzo.HeavenCompositor disappeared");
            bar->m_compositor.reset();
            bar->onCompositorChanged.notify(bar.get());
        }
        else
        {
            HNLog(CZInfo, CZLN, "org.cuarzo.HeavenCompositor owner changed");

            if (bar->m_compositor)
                bar->m_compositor->m_id = new_owner;
            else
            {
                bar->m_compositor = std::unique_ptr<HNCompositor>(new HNCompositor(new_owner));
                bar->onCompositorChanged.notify(bar.get());
            }
        }

        return 0;
    }

    static int SetActiveClient(sd_bus_message *m, void *, sd_bus_error *)
    {
        bool success { false };
        auto bar { s_bar.lock() };
        auto *sender { sd_bus_message_get_sender(m) };

        if (bar->compositor() && strcmp(sender, bar->compositor()->id().c_str()) == 0)
        {
            const char *id { "" };
            const char *appId { "" };
            const char *appName { "" };
            UInt32 pid { 0 }, uid { 0 }, gid { 0 };

            if (sd_bus_message_read(m, "suuuss", &id, &pid, &uid, &gid, &appId, &appName) < 0)
            {
                HNLog(CZWarning, CZLN, "DBus <- SetActiveClient: invalid arguments from compositor");
                return sd_bus_reply_method_return(m, "b", false);
            }

            success = true;

            HNLog(CZDebug, CZLN, "DBus <- SetActiveClient(id={}, pid={}, uid={}, gid={}, appId={}, appName={}) from compositor",
                  id, pid, uid, gid, appId, appName);

            // Cache the credentials/identity so they can be applied when the client registers (if it hasn't yet),
            // and so a native (non-Heaven) active client can still be identified.
            const bool identityChanged {
                bar->m_activePid != pid ||
                bar->m_activeUid != uid ||
                bar->m_activeGid != gid ||
                bar->m_activeAppId != appId ||
                bar->m_activeAppName != appName };

            bar->m_activePid = pid;
            bar->m_activeUid = uid;
            bar->m_activeGid = gid;
            bar->m_activeAppId = appId;
            bar->m_activeAppName = appName;

            HNClient *client { id[0] != '\0' ? bar->getClientById(id) : nullptr };

            if (client)
            {
                client->m_pid = pid;
                client->m_uid = uid;
                client->m_gid = gid;
            }

            // A Heaven client id that hasn't registered yet is treated as a native client until it
            // registers (see RegisterClient).
            const bool changed { client != bar->m_activeClient || bar->m_activeClientId != id || identityChanged };
            bar->m_activeClientId = id;
            bar->m_activeClient = client;

            if (id[0] != '\0' && !client)
                HNLog(CZDebug, CZLN, "Client {} set active but still not registered", id);

            if (changed)
            {
                if (client)
                    HNLog(CZDebug, CZLN, "Event onActiveClientChanged: active client = {}", id);
                else
                    HNLog(CZDebug, CZLN, "Event onActiveClientChanged: {}",
                          (pid != 0 || appId[0] != '\0' || appName[0] != '\0') ? "unregistered client" : "no active client");
                bar->onActiveClientChanged.notify(bar.get());
            }
        }

        return sd_bus_reply_method_return(m, "b", success);
    }

    static int RegisterClient(sd_bus_message *m, void */*userdata*/, sd_bus_error */*ret_error*/)
    {
        bool success { true };
        auto bar { s_bar.lock() };

        HNLog(CZDebug, CZLN, "DBus <- RegisterClient from {}", sd_bus_message_get_sender(m));

        if (bar->m_clients.contains(sd_bus_message_get_sender(m)))
        {
            HNLog(CZWarning, CZLN, "Rejected method: Client already registered {}", sd_bus_message_get_sender(m));
            success = false;
        }
        else
        {
            auto client { std::shared_ptr<HNClient>(new HNClient(sd_bus_message_get_sender(m))) };
            bar->m_clients[client->id()] = client;
            HNLog(CZInfo, CZLN, "New client: {}", client->id());
            HNLog(CZDebug, CZLN, "Event onClientCreated: {}", client->id());
            bar->onClientCreated.notify(client.get());

            if (client->id() == bar->m_activeClientId)
            {
                // Apply the credentials the compositor sent with SetActiveClient before this
                // client had registered.
                client->m_pid = bar->m_activePid;
                client->m_uid = bar->m_activeUid;
                client->m_gid = bar->m_activeGid;
                bar->m_activeClient = client.get();
                HNLog(CZDebug, CZLN, "Event onActiveClientChanged: active client = {} (registered)", client->id());
                bar->onActiveClientChanged.notify(bar.get());
            }
        }

        return sd_bus_reply_method_return(m, "b", success);
    }

    static int SetClientName(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            const char *name;
            sd_bus_message_read(m, "s", &name);
            HNLog(CZDebug, CZLN, "DBus <- SetClientName(name={}) from {}", name, cli->id());
            cli->m_events.push(std::make_unique<HNClientNameChangedEvent>(name));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetClientTopbar(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id;
            sd_bus_message_read(m, "u", &id);
            HNLog(CZDebug, CZLN, "DBus <- SetClientTopbar(id={}) from {}", id, cli->id());
            cli->m_events.push(std::make_unique<HNClientTopbarChangedEvent>(id));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int CreateObject(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id, type;
            sd_bus_message_read(m, "uu", &id, &type);
            HNLog(CZDebug, CZLN, "DBus <- CreateObject(id={}, type={}) from {}", id, type, cli->id());

            if (id > 0 && HNObject::IsValidType(type))
                cli->m_events.push(std::make_unique<HNObjectCreatedEvent>(id, (HNObject::Type)type));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int DestroyObject(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        UInt32 id { 0 };

        if (cli)
        {
            sd_bus_message_read(m, "u", &id);
            HNLog(CZDebug, CZLN, "DBus <- DestroyObject(id={}) from {}", id, cli->id());

            if (id > 0)
                cli->m_events.push(std::make_unique<HNObjectDestroyedEvent>(id));
        }

        /* The reply carries the object id back so the client can safely reuse it. */
        return sd_bus_reply_method_return(m, "u", id);
    }

    static int SetObjectTitle(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id;
            const char *title;
            sd_bus_message_read(m, "us", &id, &title);
            HNLog(CZDebug, CZLN, "DBus <- SetObjectTitle(id={}, title={}) from {}", id, title, cli->id());

            if (id > 0)
                cli->m_events.push(std::make_unique<HNObjectTitleChangedEvent>(id, title));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetObjectParent(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id, parentId;
            sd_bus_message_read(m, "uu", &id, &parentId);
            HNLog(CZDebug, CZLN, "DBus <- SetObjectParent(id={}, parent={}) from {}", id, parentId, cli->id());

            if (id > 0)
                cli->m_events.push(std::make_unique<HNObjectParentChangedEvent>(id, parentId));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int InsertObjectBefore(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id, siblingId;
            sd_bus_message_read(m, "uu", &id, &siblingId);
            HNLog(CZDebug, CZLN, "DBus <- InsertObjectBefore(id={}, sibling={}) from {}", id, siblingId, cli->id());

            if (id > 0)
                cli->m_events.push(std::make_unique<HNObjectInsertedBeforeEvent>(id, siblingId));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetObjectIcon(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id;
            const char *icon;
            sd_bus_message_read(m, "us", &id, &icon);
            HNLog(CZDebug, CZLN, "DBus <- SetObjectIcon(id={}, icon={}) from {}", id, icon, cli->id());

            if (id > 0)
                cli->m_events.push(std::make_unique<HNObjectIconChangedEvent>(id, icon));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetObjectIconFlat(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id;
            int isFlat;
            sd_bus_message_read(m, "ub", &id, &isFlat);
            HNLog(CZDebug, CZLN, "DBus <- SetObjectIconFlat(id={}, flat={}) from {}", id, isFlat != 0, cli->id());

            if (id > 0)
                cli->m_events.push(std::make_unique<HNObjectIconFlatChangedEvent>(id, isFlat != 0));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetObjectEnabled(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id;
            int enabled;
            sd_bus_message_read(m, "ub", &id, &enabled);
            HNLog(CZDebug, CZLN, "DBus <- SetObjectEnabled(id={}, enabled={}) from {}", id, enabled != 0, cli->id());

            if (id > 0)
                cli->m_events.push(std::make_unique<HNObjectEnabledChangedEvent>(id, enabled != 0));
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetObjectShortcut(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id { 0 }, modifiers { 0 }, key { 0 };

            if (sd_bus_message_read(m, "uuu", &id, &modifiers, &key) >= 0 && id > 0)
            {
                const HNShortcut shortcut { modifiers, key };
                HNLog(CZDebug, CZLN, "DBus <- SetObjectShortcut(id={}, shortcut={}) from {}", id, shortcut.toString(), cli->id());
                cli->m_events.push(std::make_unique<HNObjectShortcutChangedEvent>(id, shortcut));
            }
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetToggleState(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id { 0 }, state { 0 };

            if (sd_bus_message_read(m, "uu", &id, &state) >= 0 && id > 0)
            {
                HNLog(CZDebug, CZLN, "DBus <- SetToggleState(id={}, state={}) from {}", id, state, cli->id());
                cli->m_events.push(std::make_unique<HNToggleStateChangedEvent>(id, state));
            }
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetToggleStyle(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id { 0 }, style { 0 };

            if (sd_bus_message_read(m, "uu", &id, &style) >= 0 && id > 0)
            {
                HNLog(CZDebug, CZLN, "DBus <- SetToggleStyle(id={}, style={}) from {}", id, style, cli->id());
                cli->m_events.push(std::make_unique<HNToggleStyleChangedEvent>(id, style));
            }
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetObjectVisible(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id { 0 };
            int visible { 1 };

            if (sd_bus_message_read(m, "ub", &id, &visible) >= 0 && id > 0)
            {
                HNLog(CZDebug, CZLN, "DBus <- SetObjectVisible(id={}, visible={}) from {}", id, visible != 0, cli->id());
                cli->m_events.push(std::make_unique<HNObjectVisibleChangedEvent>(id, visible != 0));
            }
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int SetObjectIconPixels(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto *cli { bar->getClientById(sd_bus_message_get_sender(m)) };

        if (cli)
        {
            UInt32 id { 0 };
            HNIconPixels pixels;
            const void *data { nullptr };
            size_t size { 0 };

            if (sd_bus_message_read(m, "uuu", &id, &pixels.width, &pixels.height) >= 0 &&
                sd_bus_message_read_array(m, 'y', &data, &size) >= 0 && id > 0)
            {
                if (size > 0 && data)
                    pixels.data.assign(static_cast<const UInt8*>(data), static_cast<const UInt8*>(data) + size);

                HNLog(CZDebug, CZLN, "DBus <- SetObjectIconPixels(id={}, size={}x{}, bytes={}) from {}",
                      id, pixels.width, pixels.height, size, cli->id());

                if (pixels.valid())
                    cli->m_events.push(std::make_unique<HNObjectIconPixelsChangedEvent>(id, std::move(pixels)));
                else
                    HNLog(CZWarning, CZLN, "Rejected icon pixels of object {} from {}: invalid size", id, cli->id());
            }
        }

        return sd_bus_reply_method_return(m, "");
    }

    static int Commit(sd_bus_message *m, void *, sd_bus_error *)
    {
        auto bar { s_bar.lock() };
        auto cli { bar->m_clients.find(sd_bus_message_get_sender(m)) };

        HNLog(CZDebug, CZLN, "DBus <- Commit from {}", sd_bus_message_get_sender(m));

        if (cli != bar->m_clients.end())
            cli->second->dispatch();

        return sd_bus_reply_method_return(m, "");
    }
};

static const sd_bus_vtable VTable[]
{
    SD_BUS_VTABLE_START(0),

    /* Compositor requests */

    SD_BUS_METHOD(
        "SetActiveClient",
        "suuuss", /* in: client id, pid, uid, gid, app id, app name
                     (pid/uid/gid optional: 0 = unset; app id/name optional: "" = unset) */
        "b",
        HNIface::SetActiveClient,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),

    /* Client Requests */

    SD_BUS_METHOD(
        "RegisterClient",
        "",
        "b",
        HNIface::RegisterClient,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetClientName",
        "s", /* Name */
        "",
        HNIface::SetClientName,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetClientTopbar",
        "u", /* Bar ID */
        "",
        HNIface::SetClientTopbar,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "CreateObject",
        "uu", /* Object ID, Object Type */
        "",
        HNIface::CreateObject,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "DestroyObject",
        "u", /* Object ID */
        "u", /* Acknowledged Object ID */
        HNIface::DestroyObject,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectTitle",
        "us", /* Object ID, Title */
        "",
        HNIface::SetObjectTitle,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectParent",
        "uu", /* Object ID, Parent ID (0 to unset parent) */
        "",
        HNIface::SetObjectParent,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "InsertObjectBefore",
        "uu", /* Object ID, Sibling ID (0 to place back) */
        "",
        HNIface::InsertObjectBefore,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectIcon",
        "us", /* Object ID, Icon Name */
        "",
        HNIface::SetObjectIcon,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectIconFlat",
        "ub", /* Object ID, Is Flat */
        "",
        HNIface::SetObjectIconFlat,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectEnabled",
        "ub", /* Object ID, Enabled State */
        "",
        HNIface::SetObjectEnabled,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectIconPixels",
        "uuuay", /* Object ID, Width, Height, Premultiplied ARGB32 pixels (empty to unset) */
        "",
        HNIface::SetObjectIconPixels,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectVisible",
        "ub", /* Object ID, Visible */
        "",
        HNIface::SetObjectVisible,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetObjectShortcut",
        "uuu", /* Object ID, Modifiers (HNShortcut::Modifier), XKB keysym (0 to unset) */
        "",
        HNIface::SetObjectShortcut,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetToggleState",
        "uu", /* Object ID, State (0 = off, 1 = on, 2 = mixed) */
        "",
        HNIface::SetToggleState,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "SetToggleStyle",
        "uu", /* Object ID, Style (0 = check mark, 1 = radio button) */
        "",
        HNIface::SetToggleStyle,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_METHOD(
        "Commit",
        "",
        "",
        HNIface::Commit,
        SD_BUS_VTABLE_UNPRIVILEGED
    ),
    SD_BUS_VTABLE_END
};

std::shared_ptr<HNBar> HNBar::GetOrMake() noexcept
{
    int r;

    if (auto bar = s_bar.lock())
        return bar;

    auto bus { CZBus::GetOrMakeUser() };

    if (!bus)
    {
        HNLog(CZFatal, CZLN, "Failed to create CZBus. Make sure a CZCore instance exists before creating a HNBar.");
        return {};
    }

    r = sd_bus_add_object_vtable(
        bus->bus(),
        NULL,
        "/org/cuarzo/HeavenBar",
        "org.cuarzo.HeavenBar",
        VTable,
        NULL);

    if (r < 0)
    {
        HNLog(CZFatal, CZLN, "Failed to add object vtable. {}", strerror(-r));
        return {};
    }

    r = sd_bus_add_match(
        bus->bus(),
        NULL,
        "type='signal',"
        "sender='org.freedesktop.DBus',"
        "interface='org.freedesktop.DBus',"
        "member='NameOwnerChanged'",
        &HNIface::ClientDisconnected,
        NULL
    );

    if (r < 0)
    {
        HNLog(CZFatal, CZLN, "Failed to add match for member='NameOwnerChanged'. {}", strerror(-r));
        return {};
    }

    r = sd_bus_add_match(
        bus->bus(),
        NULL,
        "type='signal',"
        "sender='org.freedesktop.DBus',"
        "interface='org.freedesktop.DBus',"
        "member='NameOwnerChanged',"
        "arg0='org.cuarzo.HeavenCompositor'",
        HNIface::CompositorChanged,
        NULL
    );

    if (r < 0)
    {
        HNLog(CZFatal, CZLN, "Failed to add signal match for arg0='org.cuarzo.HeavenCompositor'. {}", strerror(-r));
        return {};
    }

    r = sd_bus_request_name(bus->bus(), "org.cuarzo.HeavenBar", 0);

    if (r < 0)
    {
        HNLog(CZFatal, CZLN, "Failed to acquire 'org.cuarzo.HeavenBar' name. {}", strerror(-r));
        return {};
    }

    auto bar { std::shared_ptr<HNBar>(new HNBar(bus)) };
    s_bar = bar;
    bar->checkCompositor();
    return bar;
}

std::shared_ptr<HNBar> HNBar::Get() noexcept
{
    return s_bar.lock();
}

HNClient *HNBar::getClientById(const char *id) const noexcept
{
    auto it { m_clients.find(id) };
    if (it == m_clients.end()) return {};
    return it->second.get();
}

HNBar::HNBar(std::shared_ptr<CZBus> bus) noexcept : m_bus(bus) {}

void HNBar::checkCompositor() noexcept
{
    sd_bus_message *reply {};

    int r = sd_bus_call_method(
        m_bus->bus(),
        "org.freedesktop.DBus",
        "/org/freedesktop/DBus",
        "org.freedesktop.DBus",
        "GetNameOwner",
        NULL,
        &reply,
        "s",
        "org.cuarzo.HeavenCompositor"
        );

    if (r >= 0)
    {
        const char *owner;
        sd_bus_message_read(reply, "s", &owner);

        if (!m_compositor)
        {
            m_compositor = std::unique_ptr<HNCompositor>(new HNCompositor(owner));
            HNLog(CZInfo, CZLN, "Compositor set: {}", compositor()->id());
            onCompositorChanged.notify(this);
        }
        else
            m_compositor->m_id = owner;
    }
}

static int IgnoreClickReply(sd_bus_message *, void *, sd_bus_error *) { return 0; }

void HNBar::sendObjectClicked(const std::string &clientId, UInt32 objectId, const std::string &activationToken) noexcept
{
    sd_bus_slot *slot { NULL };

    HNLog(CZDebug, CZLN, "DBus -> ObjectClicked(id={}, token={}) to {}", objectId, activationToken.empty() ? "no" : "yes", clientId);

    sd_bus_call_method_async(
        m_bus->bus(),
        &slot,
        clientId.c_str(),
        "/org/cuarzo/HeavenClient",
        "org.cuarzo.HeavenClient",
        "ObjectClicked",
        IgnoreClickReply,
        NULL,
        "us",
        objectId,
        activationToken.c_str());
}

void HNBar::sendAppMenuAction(const std::string &clientId, const char *method, const std::string &activationToken) noexcept
{
    sd_bus_slot *slot { NULL };

    HNLog(CZDebug, CZLN, "DBus -> {}(token={}) to {}", method, activationToken.empty() ? "no" : "yes", clientId);

    sd_bus_call_method_async(
        m_bus->bus(),
        &slot,
        clientId.c_str(),
        "/org/cuarzo/HeavenClient",
        "org.cuarzo.HeavenClient",
        method,
        IgnoreClickReply,
        NULL,
        "s",
        activationToken.c_str());
}

// A MenuAboutToShow call waiting for the client's reply. onReady runs exactly once: on the reply (or
// its error), or when the timer expires first, which also cancels the call. The timeout is enforced
// with a CZTimer rather than by sd-bus, which only times calls out if the event loop processes the
// bus when they expire.
struct PendingAboutToShow
{
    std::function<void()> onReady;
    sd_bus_slot *slot { nullptr };
    std::shared_ptr<PendingAboutToShow> self; // Alive until finished
    bool done { false };

    void finish(const char *reason) noexcept
    {
        if (done)
            return;

        done = true;
        HNLog(CZ::CZDebug, CZLN, "DBus <- MenuAboutToShow: {}", reason);

        // No reply callback after this (safe from within it: sd-bus holds a reference meanwhile)
        sd_bus_slot_unref(slot);
        slot = nullptr;

        auto cb { std::move(onReady) };
        auto keepAlive { std::move(self) };

        if (cb)
            cb();
    }
};

static int MenuAboutToShowReply(sd_bus_message *m, void *userdata, sd_bus_error *)
{
    auto *pending { static_cast<PendingAboutToShow*>(userdata) };
    pending->finish(sd_bus_message_is_method_error(m, NULL) ? "error (showing the menu anyway)" : "reply");
    return 0;
}

void HNBar::sendMenuAboutToShow(const std::string &clientId, UInt32 menuId, std::function<void()> onReady, UInt32 timeoutMs) noexcept
{
    HNLog(CZDebug, CZLN, "DBus -> MenuAboutToShow(id={}) to {}", menuId, clientId);

    auto pending { std::make_shared<PendingAboutToShow>() };
    pending->onReady = std::move(onReady);
    pending->self = pending;

    sd_bus_message *m { NULL };

    int r = sd_bus_message_new_method_call(
        m_bus->bus(),
        &m,
        clientId.c_str(),
        "/org/cuarzo/HeavenClient",
        "org.cuarzo.HeavenClient",
        "MenuAboutToShow");

    if (r >= 0)
        r = sd_bus_message_append(m, "u", menuId);

    if (r >= 0)
        r = sd_bus_call_async(m_bus->bus(), &pending->slot, m, MenuAboutToShowReply, pending.get(), 0);

    sd_bus_message_unref(m);

    if (r < 0)
    {
        pending->slot = nullptr;
        pending->finish("failed to send (showing the menu anyway)");
        return;
    }

    CZTimer::OneShot(timeoutMs, [pending](CZTimer *){
        pending->finish("timed out (showing the menu anyway)");
    });
}

void HNBar::sendMenuClosed(const std::string &clientId, UInt32 menuId) noexcept
{
    sd_bus_slot *slot { NULL };

    HNLog(CZDebug, CZLN, "DBus -> MenuClosed(id={}) to {}", menuId, clientId);

    sd_bus_call_method_async(
        m_bus->bus(),
        &slot,
        clientId.c_str(),
        "/org/cuarzo/HeavenClient",
        "org.cuarzo.HeavenClient",
        "MenuClosed",
        IgnoreClickReply,
        NULL,
        "u",
        menuId);
}

void HNBar::sendWindowAction(const char *method) noexcept
{
    if (!m_compositor)
        return;

    sd_bus_slot *slot { NULL };

    HNLog(CZDebug, CZLN, "DBus -> {} to compositor", method);

    sd_bus_call_method_async(
        m_bus->bus(),
        &slot,
        m_compositor->id().c_str(),
        "/org/cuarzo/HeavenCompositor",
        "org.cuarzo.HeavenCompositor",
        method,
        IgnoreClickReply,
        NULL,
        "");
}

void HNBar::hideActiveClient() noexcept  { sendWindowAction("HideActiveClient"); }
void HNBar::hideOtherClients() noexcept  { sendWindowAction("HideOtherClients"); }
void HNBar::showAllClients() noexcept    { sendWindowAction("ShowAllClients"); }

void HNBar::toggleActiveClientMinimized() noexcept  { sendWindowAction("ToggleActiveClientMinimized"); }
void HNBar::toggleActiveClientMaximized() noexcept  { sendWindowAction("ToggleActiveClientMaximized"); }
void HNBar::toggleActiveClientFullscreen() noexcept { sendWindowAction("ToggleActiveClientFullscreen"); }
void HNBar::closeActiveClient() noexcept            { sendWindowAction("CloseActiveClient"); }
