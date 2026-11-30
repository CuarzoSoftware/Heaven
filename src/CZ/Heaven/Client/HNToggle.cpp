#include <CZ/Heaven/Client/HNToggle.h>
#include <CZ/Heaven/Client/HNClient.h>

using namespace CZ;
using namespace CZ::HNClientAPI;

std::shared_ptr<HNToggle> HNToggle::Make(const std::string &title, const std::string &icon, const HNShortcut &shortcut, bool checked, bool enabled, HNObject *parent) noexcept
{
    auto client { HNClient::Get() };

    if (!client) return {};

    auto id { client->getFreeObjectID() };

    if (id == 0) return {};

    auto obj { std::shared_ptr<HNToggle>(new HNToggle(client, id))};

    obj->setTitle(title);
    obj->setIcon(icon);
    obj->setShortcut(shortcut);
    obj->setChecked(checked);
    obj->setEnabled(enabled);
    obj->setParent(parent);

    return obj;
}

void HNToggle::setState(State state) noexcept
{
    if (m_state == state)
        return;
    m_state = state;
    client()->sendToggleState(this);
}

void HNToggle::setStyle(Style style) noexcept
{
    if (m_style == style)
        return;
    m_style = style;
    client()->sendToggleStyle(this);
}
