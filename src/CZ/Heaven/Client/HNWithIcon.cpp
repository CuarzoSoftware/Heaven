#include <CZ/Heaven/Client/HNClient.h>
#include <CZ/Heaven/Client/HNWithIcon.h>
#include <cstring>

using namespace CZ;
using namespace CZ::HNClientAPI;

void HNWithIcon::setIcon(const std::string &icon) noexcept
{
    if (m_icon == icon) return;
    m_icon = icon;

    auto cli { HNClient::Get() };
    cli->sendObjectIcon(this);
}

void HNWithIcon::setIconFlat(bool flat) noexcept
{
    if (m_isFlat == flat) return;
    m_isFlat = flat;

    auto cli { HNClient::Get() };
    cli->sendObjectIconFlat(this);
}

bool HNWithIcon::setIconPixels(const HNIconPixels &pixels) noexcept
{
    if (!pixels.valid())
        return false;

    if (m_iconPixels == pixels)
        return true;

    m_iconPixels = pixels;

    auto cli { HNClient::Get() };
    cli->sendObjectIconPixels(this);
    return true;
}

bool HNWithIcon::setIconPixels(UInt32 width, UInt32 height, const void *argb32, UInt32 stride) noexcept
{
    if (!argb32 || width == 0 || height == 0)
        return setIconPixels(HNIconPixels {});

    if (width > HNIconPixels::MaxSize || height > HNIconPixels::MaxSize)
        return false;

    const size_t rowBytes { size_t(width) * 4 };

    if (stride == 0)
        stride = UInt32(rowBytes);
    else if (stride < rowBytes)
        return false;

    HNIconPixels pixels;
    pixels.width = width;
    pixels.height = height;
    pixels.data.resize(rowBytes * height);

    const auto *src { static_cast<const UInt8*>(argb32) };

    for (UInt32 y = 0; y < height; y++)
        std::memcpy(pixels.data.data() + rowBytes * y, src + size_t(stride) * y, rowBytes);

    return setIconPixels(pixels);
}
