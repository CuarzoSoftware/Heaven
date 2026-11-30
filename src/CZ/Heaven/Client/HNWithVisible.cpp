#include <CZ/Heaven/Client/HNClient.h>
#include <CZ/Heaven/Client/HNWithVisible.h>

using namespace CZ;
using namespace CZ::HNClientAPI;

void HNWithVisible::setVisible(bool visible) noexcept
{
    if (m_visible == visible) return;
    m_visible = visible;

    auto cli { HNClient::Get() };
    cli->sendObjectVisible(this);
}
