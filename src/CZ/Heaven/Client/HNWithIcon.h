#ifndef HNWITHICON_H
#define HNWITHICON_H

#include <CZ/Heaven/Heaven.h>
#include <CZ/Heaven/HNIconPixels.h>
#include <string>

/**
 * @brief Mixin interface for client objects that expose an icon.
 *
 * The icon is either a freedesktop icon name (looked up in the bar's icon theme) or pixels, for
 * artwork that isn't in the theme. The bar shows the pixels if both are set.
 */
class CZ::HNClientAPI::HNWithIcon
{
public:
    /**
     * @brief Returns the current icon name.
     *
     * @return Const reference to the icon name string (may be empty).
     */
    const std::string &icon() const noexcept { return m_icon; }

    /**
     * @brief Updates the icon name and notifies the bar.
     *
     * If the new icon equals the current one, nothing is sent. Otherwise the
     * change is queued and delivered to the bar on the next commit().
     *
     * @param icon New icon name.
     */
    void setIcon(const std::string &icon) noexcept;

    /**
     * @brief Returns whether the icon should be rendered flat (e.g. as a monochrome template).
     *
     * @return `true` if the icon is flat (default), `false` otherwise.
     */
    bool isFlat() const noexcept { return m_isFlat; }

    /**
     * @brief Sets whether the icon should be rendered flat and notifies the bar.
     *
     * If the new value equals the current one, nothing is sent. Otherwise the
     * change is queued and delivered to the bar on the next commit().
     *
     * @param flat `true` for a flat icon (default), `false` otherwise.
     */
    void setIconFlat(bool flat = true) noexcept;

    /**
     * @brief Returns the icon pixels (empty() if the icon is given by name only).
     */
    const HNIconPixels &iconPixels() const noexcept { return m_iconPixels; }

    /**
     * @brief Sets the icon from pixels and notifies the bar.
     *
     * The change is queued and delivered to the bar on the next commit(). See HNIconPixels for the
     * pixel format and size limits.
     *
     * @param pixels The icon, or an empty HNIconPixels to remove it (the icon name is used then).
     * @return false if @p pixels is not HNIconPixels::valid() (nothing changes then).
     */
    bool setIconPixels(const HNIconPixels &pixels) noexcept;

    /**
     * @brief Sets the icon from a premultiplied ARGB32 buffer (see HNIconPixels).
     *
     * @param width  Width in pixels (at most HNIconPixels::MaxSize).
     * @param height Height in pixels (at most HNIconPixels::MaxSize).
     * @param argb32 Top-left pixel. nullptr (or a zero size) removes the pixels.
     * @param stride Bytes per row of @p argb32 (0 = width * 4).
     * @return false if the size is invalid (nothing changes then).
     */
    bool setIconPixels(UInt32 width, UInt32 height, const void *argb32, UInt32 stride = 0) noexcept;

    /// Virtual destructor (makes the mixin polymorphic for safe cross-casts).
    virtual ~HNWithIcon() noexcept = default;

protected:
    friend class HNClient;
    std::string m_icon;
    HNIconPixels m_iconPixels;
    bool m_isFlat { true };
};

#endif // HNWITHICON_H
