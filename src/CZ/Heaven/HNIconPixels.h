#ifndef HNICONPIXELS_H
#define HNICONPIXELS_H

#include <CZ/Heaven/Heaven.h>
#include <CZ/Core/Cuarzo.h>
#include <vector>

/**
 * @brief An icon given as pixels, for icons that aren't part of the icon theme (e.g. an app's own
 *        artwork, a website's favicon or a contact's picture).
 *
 * The pixels are 32-bit premultiplied ARGB in native byte order, i.e. each pixel is a `UInt32`
 * `0xAARRGGBB` (`DRM_FORMAT_ARGB8888` / `QImage::Format_ARGB32_Premultiplied` on little-endian
 * machines), rows packed tightly (stride = width * 4).
 *
 * When an object has both pixels and an icon name, the bar shows the pixels. The bar scales them to
 * its icon size, so they should be at least as large as a menu icon on a 2x screen (32x32) and at
 * most MaxSize on each side.
 */
struct CZ::HNIconPixels
{
    /// Largest accepted width/height. Bigger icons are rejected by both ends.
    static constexpr UInt32 MaxSize { 256 };

    UInt32 width { 0 };
    UInt32 height { 0 };

    /// width * height * 4 bytes (see above), empty if there are no pixels.
    std::vector<UInt8> data;

    /// Whether there are no pixels.
    bool empty() const noexcept { return width == 0 || height == 0 || data.empty(); }

    /// Whether the size is within MaxSize and data matches it (or everything is empty).
    bool valid() const noexcept
    {
        if (width == 0 && height == 0 && data.empty())
            return true;

        return width > 0 && height > 0 && width <= MaxSize && height <= MaxSize &&
               data.size() == size_t(width) * size_t(height) * 4;
    }

    bool operator==(const HNIconPixels &other) const noexcept = default;
};

#endif // HNICONPIXELS_H
