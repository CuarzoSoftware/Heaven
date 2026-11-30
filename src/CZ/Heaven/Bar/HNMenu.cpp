#include <CZ/Heaven/Bar/HNMenu.h>
#include <CZ/Heaven/Bar/HNClient.h>
#include <CZ/Heaven/Bar/HNBar.h>

using namespace CZ::HNBarAPI;

void HNMenu::aboutToShow(std::function<void()> onReady, UInt32 timeoutMs) noexcept
{
    auto bar { HNBar::Get() };

    if (!bar || !m_client)
    {
        if (onReady)
            onReady();
        return;
    }

    bar->sendMenuAboutToShow(m_client->id(), m_id, std::move(onReady), timeoutMs);
}

void HNMenu::closed() noexcept
{
    auto bar { HNBar::Get() };

    if (!bar || !m_client)
        return;

    bar->sendMenuClosed(m_client->id(), m_id);
}
