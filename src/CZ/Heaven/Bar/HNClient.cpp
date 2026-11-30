#include <CZ/Heaven/Bar/HNClient.h>
#include <CZ/Heaven/Bar/HNTopbar.h>
#include <CZ/Heaven/Bar/HNBar.h>
#include <CZ/Heaven/Bar/HNMenu.h>
#include <CZ/Heaven/Bar/HNAction.h>
#include <CZ/Heaven/Bar/HNToggle.h>
#include <CZ/Heaven/Bar/HNDivider.h>
#include <CZ/Heaven/Bar/HNEvent.h>
#include <CZ/Heaven/Bar/HNLog.h>

using namespace CZ::HNBarAPI;

CZ::HNBarAPI::HNClient::~HNClient() noexcept = default;

void HNClient::about(const std::string &activationToken) noexcept
{
    if (auto bar { HNBar::Get() })
        bar->sendAppMenuAction(m_id, "About", activationToken);
}

void HNClient::settings(const std::string &activationToken) noexcept
{
    if (auto bar { HNBar::Get() })
        bar->sendAppMenuAction(m_id, "Settings", activationToken);
}

void HNClient::quit(const std::string &activationToken) noexcept
{
    if (auto bar { HNBar::Get() })
        bar->sendAppMenuAction(m_id, "Quit", activationToken);
}

static bool IsObjectOrSubchildOf(HNObject *obj, HNObject *possibleParent) noexcept
{
    if (!obj) return false;
    if (obj == possibleParent) return true;

    auto *withParent { dynamic_cast<HNWithParent*>(obj) };

    if (!withParent) return false;

    return IsObjectOrSubchildOf(withParent->parent(), possibleParent);
}

void CZ::HNBarAPI::HNClient::dispatch() noexcept
{
    auto bar { HNBar::Get() };
    if (!bar) return;

    while (!m_events.empty())
    {
        auto event { std::move(m_events.front()) };
        m_events.pop();

        switch (event->type) {
        case HNEvent::ClientNameChanged:
        {
            auto *e { static_cast<HNClientNameChangedEvent*>(event.get()) };

            if (e->name == m_name)
                continue;

            m_name = e->name;
            HNLog(CZDebug, CZLN, "Event onClientNameChanged: {} -> {}", id(), m_name);
            bar->onClientNameChanged.notify(this);
            break;
        }
        case HNEvent::ClientTopbarChanged:
        {
            auto *e { static_cast<HNClientTopbarChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->topbarId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Attempt to activate non-existent topbar");
                continue;
            }

            auto topbar { dynamic_pointer_cast<HNTopbar>((*it).second) };

            if (!topbar)
            {
                HNLog(CZDebug, CZLN, "Object is not a topbar");
                continue;
            }

            if (topbar.get() == m_activeTopbar.lock().get())
                continue;

            m_activeTopbar = topbar;
            HNLog(CZDebug, CZLN, "Event onClientTopbarChanged: {} topbar = {}", id(), e->topbarId);
            bar->onClientTopbarChanged.notify(this);
            break;
        }
        case HNEvent::ObjectCreated:
        {
            auto *e { static_cast<HNObjectCreatedEvent*>(event.get()) };

            if (e->objectId == 0)
            {
                HNLog(CZDebug, CZLN, "Invalid object id 0");
                continue;
            }

            if (m_objects.contains(e->objectId))
            {
                HNLog(CZDebug, CZLN, "Object id {} already in use", e->objectId);
                continue;
            }

            std::shared_ptr<HNObject> obj;

            switch (e->objectType) {
            case HNObject::Type::Topbar:
                obj = std::shared_ptr<HNTopbar>(new HNTopbar(e->objectId));
                break;
            case HNObject::Type::Menu:
                obj = std::shared_ptr<HNMenu>(new HNMenu(e->objectId));
                break;
            case HNObject::Type::Action:
                obj = std::shared_ptr<HNAction>(new HNAction(e->objectId));
                break;
            case HNObject::Type::Toggle:
                obj = std::shared_ptr<HNToggle>(new HNToggle(e->objectId));
                break;
            case HNObject::Type::Divider:
                obj = std::shared_ptr<HNDivider>(new HNDivider(e->objectId));
                break;
            default:
                continue;
            }

            obj->m_client = this;
            m_objects[e->objectId] = obj;
            HNLog(CZDebug, CZLN, "Event onObjectCreated: id={} type={}", e->objectId, (int)e->objectType);
            bar->onObjectCreated.notify(obj.get());
            break;
        }
        case HNEvent::ObjectDestroyed:
        {
            auto *e { static_cast<HNObjectDestroyedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            // Keep the object alive until after the destroyed signal is emitted.
            auto obj { it->second };

            if (auto topbar = dynamic_cast<HNTopbar*>(obj.get()))
            {
                if (topbar == m_activeTopbar.lock().get())
                {
                    m_activeTopbar.reset();
                    HNLog(CZDebug, CZLN, "Event onClientTopbarChanged: {} active topbar destroyed", id());
                    bar->onClientTopbarChanged.notify(this);
                }
            }

            // Detach the object from its parent, if any.
            if (auto withParent = dynamic_cast<HNWithParent*>(obj.get()))
            {
                if (auto *parentObj = withParent->m_parent)
                {
                    auto *withChildren { dynamic_cast<HNWithChildren*>(parentObj) };
                    withChildren->m_children.erase(withParent->m_parentLink);
                    withParent->m_parent = nullptr;
                    HNLog(CZDebug, CZLN, "Event onObjectParentChanged: id={} detached (destroyed)", e->objectId);
                    bar->onObjectParentChanged.notify(obj.get());
                }
            }

            // Detach every child of the object, if any.
            if (auto withChildren = dynamic_cast<HNWithChildren*>(obj.get()))
            {
                while (!withChildren->children().empty())
                {
                    auto *childObj { withChildren->m_children.back() };
                    auto *childWithParent { dynamic_cast<HNWithParent*>(childObj) };
                    withChildren->m_children.pop_back();
                    childWithParent->m_parent = nullptr;
                    HNLog(CZDebug, CZLN, "Event onObjectParentChanged: child of destroyed id={} detached", e->objectId);
                    bar->onObjectParentChanged.notify(childObj);
                }
            }

            m_objects.erase(it);
            HNLog(CZDebug, CZLN, "Event onObjectDestroyed: id={}", e->objectId);
            bar->onObjectDestroyed.notify(obj.get());
            break;
        }
        case HNEvent::ObjectTitleChanged:
        {
            auto *e { static_cast<HNObjectTitleChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withTitle { dynamic_cast<HNWithTitle*>(it->second.get()) };

            if (!withTitle)
            {
                HNLog(CZDebug, CZLN, "Object {} type has no title", e->objectId);
                continue;
            }

            if (withTitle->title() == e->title)
                continue;

            withTitle->m_title = e->title;
            HNLog(CZDebug, CZLN, "Event onObjectTitleChanged: id={} title={}", e->objectId, e->title);
            bar->onObjectTitleChanged.notify(it->second.get());
            break;
        }
        case HNEvent::ObjectParentChanged:
        {
            auto *e { static_cast<HNObjectParentChangedEvent*>(event.get()) };
            auto child { m_objects.find(e->objectId) };

            if (child == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withParent { dynamic_cast<HNWithParent*>(child->second.get()) };

            if (!withParent)
            {
                HNLog(CZDebug, CZLN, "Object {} type cannot have a parent", e->objectId);
                continue;
            }

            if (e->parentId == 0)
            {
                if (!withParent->parent())
                    continue;

                auto *withChildren { dynamic_cast<HNWithChildren*>(withParent->m_parent) };
                withChildren->m_children.erase(withParent->m_parentLink);
                withParent->m_parent = nullptr;
                HNLog(CZDebug, CZLN, "Event onObjectParentChanged: id={} unparented", e->objectId);
                bar->onObjectParentChanged.notify(child->second.get());
            }
            else
            {
                auto parent { m_objects.find(e->parentId) };

                if (parent == m_objects.end())
                {
                    HNLog(CZDebug, CZLN, "Invalid object id {}", e->parentId);
                    continue;
                }

                if (withParent->parent() == parent->second.get())
                    continue;

                auto *parentWithChildren { dynamic_cast<HNWithChildren*>(parent->second.get()) };

                if (!parentWithChildren)
                {
                    HNLog(CZDebug, CZLN, "Object {} cannot host children", e->parentId);
                    continue;
                }

                if (IsObjectOrSubchildOf(parent->second.get(), child->second.get()))
                {
                    HNLog(CZDebug, CZLN, "The new parent {} is equal or a subchild of the object {}", e->parentId, e->objectId);
                    continue;
                }

                if (parent->second->type() == HNObject::Topbar && child->second->type() != HNObject::Menu)
                {
                    HNLog(CZDebug, CZLN, "HNTopbar can only host HNMenus");
                    continue;
                }

                if (withParent->parent())
                {
                    auto *withChildren { dynamic_cast<HNWithChildren*>(withParent->m_parent) };
                    withChildren->m_children.erase(withParent->m_parentLink);
                    withParent->m_parent = nullptr;
                }

                parentWithChildren->m_children.emplace_back(child->second.get());
                withParent->m_parent = parent->second.get();
                withParent->m_parentLink = std::prev(parentWithChildren->m_children.end());
                HNLog(CZDebug, CZLN, "Event onObjectParentChanged: id={} parent={}", e->objectId, e->parentId);
                bar->onObjectParentChanged.notify(child->second.get());
            }

            break;
        }
        case HNEvent::ObjectInsertedBefore:
        {
            auto *e { static_cast<HNObjectInsertedBeforeEvent*>(event.get()) };

            if (e->objectId == e->siblingId)
            {
                HNLog(CZDebug, CZLN, "Object and sibling are the same");
                continue;
            }

            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withParent { dynamic_cast<HNWithParent*>(it->second.get()) };

            if (!withParent)
            {
                HNLog(CZDebug, CZLN, "Object {} type cannot have a parent", e->objectId);
                continue;
            }

            if (e->siblingId == 0)
            {
                if (withParent->parent())
                {
                    auto *withChildren { dynamic_cast<HNWithChildren*>(withParent->parent()) };

                    if (withChildren->children().back() == it->second.get())
                        continue;

                    withChildren->m_children.erase(withParent->m_parentLink);
                    withChildren->m_children.emplace_back(it->second.get());
                    withParent->m_parentLink = std::prev(withChildren->m_children.end());
                    HNLog(CZDebug, CZLN, "Event onObjectInsertedBefore: id={} moved to back", e->objectId);
                    bar->onObjectInsertedBefore.notify(it->second.get(), nullptr);
                }
                else
                    continue;
            }
            else
            {
                auto sibling { m_objects.find(e->siblingId) };

                if (sibling == m_objects.end())
                {
                    HNLog(CZDebug, CZLN, "Invalid sibling id {}", e->siblingId);
                    continue;
                }

                auto *siblingWithParent { dynamic_cast<HNWithParent*>(sibling->second.get()) };

                if (!siblingWithParent)
                {
                    HNLog(CZDebug, CZLN, "Sibling {} type cannot have a parent", e->siblingId);
                    continue;
                }

                if (!siblingWithParent->parent())
                {
                    HNLog(CZDebug, CZLN, "Sibling {} has no parent", e->siblingId);
                    continue;
                }

                if (siblingWithParent->parent()->type() == HNObject::Topbar && it->second->type() != HNObject::Menu)
                {
                    HNLog(CZDebug, CZLN, "HNTopbar can only host HNMenus");
                    continue;
                }

                if (withParent->parent() == siblingWithParent->parent())
                {
                    auto *withChildren { dynamic_cast<HNWithChildren*>(withParent->parent()) };

                    if (siblingWithParent->m_parentLink != withChildren->m_children.begin() &&
                        std::prev(siblingWithParent->m_parentLink) == withParent->m_parentLink)
                        continue;

                    withChildren->m_children.erase(withParent->m_parentLink);
                    withParent->m_parentLink = withChildren->m_children.insert(
                        siblingWithParent->m_parentLink,
                        it->second.get());

                    HNLog(CZDebug, CZLN, "Event onObjectInsertedBefore: id={} before sibling={}", e->objectId, e->siblingId);
                    bar->onObjectInsertedBefore.notify(it->second.get(), sibling->second.get());
                }
                else
                {
                    if (withParent->parent())
                    {
                        auto *withChildren { dynamic_cast<HNWithChildren*>(withParent->parent()) };
                        withChildren->m_children.erase(withParent->m_parentLink);
                    }
                    auto *withChildren { dynamic_cast<HNWithChildren*>(siblingWithParent->parent()) };
                    withParent->m_parent = siblingWithParent->parent();
                    withParent->m_parentLink = withChildren->m_children.insert(
                        siblingWithParent->m_parentLink,
                        it->second.get());

                    HNLog(CZDebug, CZLN, "Event onObjectInsertedBefore: id={} before sibling={} (reparented)", e->objectId, e->siblingId);
                    bar->onObjectInsertedBefore.notify(it->second.get(), sibling->second.get());
                }
            }

            break;
        }
        case HNEvent::ObjectIconChanged:
        {
            auto *e { static_cast<HNObjectIconChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withIcon { dynamic_cast<HNWithIcon*>(it->second.get()) };

            if (!withIcon)
            {
                HNLog(CZDebug, CZLN, "Object {} type has no icon", e->objectId);
                continue;
            }

            if (withIcon->icon() == e->icon)
                continue;

            withIcon->m_icon = e->icon;
            HNLog(CZDebug, CZLN, "Event onObjectIconChanged: id={} icon={}", e->objectId, e->icon);
            bar->onObjectIconChanged.notify(it->second.get());
            break;
        }
        case HNEvent::ObjectIconFlatChanged:
        {
            auto *e { static_cast<HNObjectIconFlatChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withIcon { dynamic_cast<HNWithIcon*>(it->second.get()) };

            if (!withIcon)
            {
                HNLog(CZDebug, CZLN, "Object {} type has no icon", e->objectId);
                continue;
            }

            if (withIcon->isFlat() == e->isFlat)
                continue;

            withIcon->m_isFlat = e->isFlat;
            HNLog(CZDebug, CZLN, "Event onObjectIconFlatChanged: id={} flat={}", e->objectId, e->isFlat);
            bar->onObjectIconFlatChanged.notify(it->second.get());
            break;
        }
        case HNEvent::ObjectEnabledChanged:
        {
            auto *e { static_cast<HNObjectEnabledChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withEnabled { dynamic_cast<HNWithEnabled*>(it->second.get()) };

            if (!withEnabled)
            {
                HNLog(CZDebug, CZLN, "Object {} type is has no 'enabled' param", e->objectId);
                continue;
            }

            if (withEnabled->enabled() == e->enabled)
                continue;

            withEnabled->m_enabled = e->enabled;
            HNLog(CZDebug, CZLN, "Event onObjectEnabledChanged: id={} enabled={}", e->objectId, e->enabled);
            bar->onObjectEnabledChanged.notify(it->second.get());
            break;
        }
        case HNEvent::ObjectShortcutChanged:
        {
            auto *e { static_cast<HNObjectShortcutChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withShortcut { dynamic_cast<HNWithShortcut*>(it->second.get()) };

            if (!withShortcut)
            {
                HNLog(CZDebug, CZLN, "Object {} type has no shortcut", e->objectId);
                continue;
            }

            if (withShortcut->shortcut() == e->shortcut)
                continue;

            withShortcut->m_shortcut = e->shortcut;
            HNLog(CZDebug, CZLN, "Event onObjectShortcutChanged: id={} shortcut={}", e->objectId, e->shortcut.toString());
            bar->onObjectShortcutChanged.notify(it->second.get());
            break;
        }
        case HNEvent::ToggleStateChanged:
        {
            auto *e { static_cast<HNToggleStateChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *toggle { dynamic_cast<HNToggle*>(it->second.get()) };

            if (!toggle)
            {
                HNLog(CZDebug, CZLN, "Object {} type is not toggle", e->objectId);
                continue;
            }

            if (!HNToggle::IsValidState(e->state))
            {
                HNLog(CZDebug, CZLN, "Invalid toggle state {}", e->state);
                continue;
            }

            if (toggle->m_state == (HNToggle::State)e->state)
                continue;

            toggle->m_state = (HNToggle::State)e->state;
            HNLog(CZDebug, CZLN, "Event onToggleCheckedChanged: id={} state={}", e->objectId, e->state);
            bar->onToggleCheckedChanged.notify(toggle);
            break;
        }
        case HNEvent::ToggleStyleChanged:
        {
            auto *e { static_cast<HNToggleStyleChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *toggle { dynamic_cast<HNToggle*>(it->second.get()) };

            if (!toggle)
            {
                HNLog(CZDebug, CZLN, "Object {} type is not toggle", e->objectId);
                continue;
            }

            if (!HNToggle::IsValidStyle(e->style))
            {
                HNLog(CZDebug, CZLN, "Invalid toggle style {}", e->style);
                continue;
            }

            if (toggle->m_style == (HNToggle::Style)e->style)
                continue;

            toggle->m_style = (HNToggle::Style)e->style;
            HNLog(CZDebug, CZLN, "Event onToggleStyleChanged: id={} style={}", e->objectId, e->style);
            bar->onToggleStyleChanged.notify(toggle);
            break;
        }
        case HNEvent::ObjectVisibleChanged:
        {
            auto *e { static_cast<HNObjectVisibleChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withVisible { dynamic_cast<HNWithVisible*>(it->second.get()) };

            if (!withVisible)
            {
                HNLog(CZDebug, CZLN, "Object {} type can't be hidden", e->objectId);
                continue;
            }

            if (withVisible->visible() == e->visible)
                continue;

            withVisible->m_visible = e->visible;
            HNLog(CZDebug, CZLN, "Event onObjectVisibleChanged: id={} visible={}", e->objectId, e->visible);
            bar->onObjectVisibleChanged.notify(it->second.get());
            break;
        }
        case HNEvent::ObjectIconPixelsChanged:
        {
            auto *e { static_cast<HNObjectIconPixelsChangedEvent*>(event.get()) };
            auto it { m_objects.find(e->objectId) };

            if (it == m_objects.end())
            {
                HNLog(CZDebug, CZLN, "Invalid object id {}", e->objectId);
                continue;
            }

            auto *withIcon { dynamic_cast<HNWithIcon*>(it->second.get()) };

            if (!withIcon)
            {
                HNLog(CZDebug, CZLN, "Object {} type has no icon", e->objectId);
                continue;
            }

            if (withIcon->m_iconPixels == e->pixels)
                continue;

            withIcon->m_iconPixels = std::move(e->pixels);
            HNLog(CZDebug, CZLN, "Event onObjectIconPixelsChanged: id={} size={}x{}", e->objectId,
                  withIcon->m_iconPixels.width, withIcon->m_iconPixels.height);
            bar->onObjectIconPixelsChanged.notify(it->second.get());
            break;
        }
        default:
            break;
        }
    }

}
