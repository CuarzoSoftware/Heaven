#ifndef HNSHORTCUT_H
#define HNSHORTCUT_H

#include <CZ/Heaven/Heaven.h>
#include <CZ/Core/Cuarzo.h>
#include <string>
#include <string_view>

/**
 * @brief A keyboard shortcut: a set of modifiers plus a key, shared by clients and bars.
 *
 * Shortcuts travel as structured data (never as display text), so each bar can render them in its
 * own style (e.g. "⌃⇧N" or "Ctrl+Shift+N") and localize them.
 *
 * The key is an XKB keysym (see `<xkbcommon/xkbcommon-keysyms.h>`). Letters are always stored in
 * lower case (`XKB_KEY_n`, never `XKB_KEY_N`): Shift is expressed through the modifiers only.
 *
 * In symbols, as on a Mac, `⌃` is Ctrl and `⌘` is Super (Meta), so the symbolic form of `Ctrl+Shift+N` is
 * "⌃⇧N" and the one of `Super+N` is "⌘N". `⎈` (the Control key's ISO symbol) and `©` are parsed as Ctrl too.
 *
 * It can be built from text, which is what the implicit constructors do, so existing code passing
 * strings keeps working:
 * - Portable text, as written by toString() or Qt's QKeySequence::PortableText: "Ctrl+Shift+N",
 *   "Alt+F4", "Del", "Ctrl++".
 * - Symbols, as written by toSymbols(): "⌃⇧N", "⌃⌫", "⌃⌥H", "⌃−", "⌘N".
 *
 * Text that can't be parsed gives an empty shortcut.
 */
struct CZ::HNShortcut
{
    /// Modifier flags.
    enum Modifier : UInt32
    {
        Ctrl  = 1u << 0, ///< Control, shown as ⌃.
        Shift = 1u << 1, ///< Shift, shown as ⇧.
        Alt   = 1u << 2, ///< Alt (Option), shown as ⌥.
        Super = 1u << 3, ///< Super (Meta, the "Windows" key), shown as ⌘.
    };

    /// Every valid modifier bit (other bits are dropped when received).
    static constexpr UInt32 ModifiersMask { Ctrl | Shift | Alt | Super };

    /// Bitset of Modifier flags.
    UInt32 modifiers { 0 };

    /// XKB keysym of the key (0 = no shortcut). Letters are lower case.
    UInt32 key { 0 };

    /// An empty shortcut.
    HNShortcut() noexcept = default;

    /// From a modifier bitset and an XKB keysym (letters are lowered).
    HNShortcut(UInt32 modifiers, UInt32 key) noexcept;

    /// Parses @p text (see FromString()). Implicit on purpose: menus can be written with plain strings.
    HNShortcut(const char *text) noexcept : HNShortcut(FromString(text ? text : "")) {}

    /// Parses @p text (see FromString()). Implicit on purpose: menus can be written with plain strings.
    HNShortcut(const std::string &text) noexcept : HNShortcut(FromString(text)) {}

    /**
     * @brief Parses a shortcut from portable text ("Ctrl+Shift+N") or symbols ("⌃⇧N").
     *
     * Modifier names are case-insensitive (Ctrl/Control, Shift, Alt/Option, Super/Meta/Win) and so
     * are key names (XKB keysym names plus Qt's: Del, Esc, Ins, PgUp, PgDown, Backspace...).
     *
     * @return The shortcut, or an empty one if @p text is empty or can't be parsed.
     */
    static HNShortcut FromString(std::string_view text) noexcept;

    /// Whether there is no shortcut (no key).
    bool empty() const noexcept { return key == 0; }

    /// Whether the shortcut has the given modifier.
    bool has(Modifier modifier) const noexcept { return (modifiers & modifier) != 0; }

    /// Portable text, e.g. "Ctrl+Shift+N" (parsed back by FromString()). Empty if empty().
    std::string toString() const noexcept;

    /// Symbols in macOS order (⌃⌥⇧⌘), e.g. "⌃⇧N" or "⌃⌫" (parsed back by FromString()). Empty if empty().
    std::string toSymbols() const noexcept;

    /// The key alone as shown in menus, e.g. "N", "⌫", "F2" or "Space". Empty if empty().
    std::string keyLabel() const noexcept;

    bool operator==(const HNShortcut &other) const noexcept = default;
};

#endif // HNSHORTCUT_H
