#include <CZ/Heaven/HNShortcut.h>
#include <xkbcommon/xkbcommon.h>
#include <algorithm>
#include <cctype>
#include <cstring>

using namespace CZ;

namespace
{
    struct Glyph
    {
        const char *text;
        UInt32 value;
    };

    // Modifier symbols, as on a Mac: ⌃ is Ctrl and ⌘ is Super (Meta, the "Windows" key). ⎈ (the
    // Control key's ISO symbol) and © are accepted as Ctrl too, and ❖ as Super.
    constexpr Glyph ModifierGlyphs[]
    {
        { "⌃", HNShortcut::Ctrl },
        { "⎈", HNShortcut::Ctrl },
        { "©", HNShortcut::Ctrl },
        { "⌘", HNShortcut::Super },
        { "⇧", HNShortcut::Shift },
        { "⌥", HNShortcut::Alt },
        { "❖", HNShortcut::Super },
    };

    // Key symbols, both ways (the first match of a keysym is the one shown).
    constexpr Glyph KeyGlyphs[]
    {
        { "⌫", XKB_KEY_BackSpace },
        { "⌦", XKB_KEY_Delete },
        { "↩", XKB_KEY_Return },
        { "⏎", XKB_KEY_Return },
        { "⌤", XKB_KEY_KP_Enter },
        { "⎋", XKB_KEY_Escape },
        { "⇥", XKB_KEY_Tab },
        { "⇤", XKB_KEY_ISO_Left_Tab },
        { "↑", XKB_KEY_Up },
        { "↓", XKB_KEY_Down },
        { "←", XKB_KEY_Left },
        { "→", XKB_KEY_Right },
        { "⇞", XKB_KEY_Page_Up },
        { "⇟", XKB_KEY_Page_Down },
        { "↖", XKB_KEY_Home },
        { "↘", XKB_KEY_End },
        { "−", XKB_KEY_minus }, // U+2212, the typographic minus
    };

    struct Name
    {
        const char *name;
        UInt32 value;
    };

    constexpr Name ModifierNames[]
    {
        { "ctrl", HNShortcut::Ctrl },
        { "control", HNShortcut::Ctrl },
        { "shift", HNShortcut::Shift },
        { "alt", HNShortcut::Alt },
        { "option", HNShortcut::Alt },
        { "super", HNShortcut::Super },
        { "meta", HNShortcut::Super },
        { "win", HNShortcut::Super },
        { "logo", HNShortcut::Super },
    };

    // Qt's (QKeySequence::PortableText) and other common names XKB doesn't know.
    constexpr Name KeyAliases[]
    {
        { "del", XKB_KEY_Delete },
        { "esc", XKB_KEY_Escape },
        { "ins", XKB_KEY_Insert },
        { "pgup", XKB_KEY_Page_Up },
        { "pgdown", XKB_KEY_Page_Down },
        { "pgdn", XKB_KEY_Page_Down },
        { "pageup", XKB_KEY_Page_Up },
        { "pagedown", XKB_KEY_Page_Down },
        { "backspace", XKB_KEY_BackSpace },
        { "enter", XKB_KEY_Return },
        { "return", XKB_KEY_Return },
        { "space", XKB_KEY_space },
        { "backtab", XKB_KEY_ISO_Left_Tab },
        { "plus", XKB_KEY_plus },
        { "minus", XKB_KEY_minus },
        { "print", XKB_KEY_Print },
        { "printscreen", XKB_KEY_Print },
    };

    // Names shown by toString() (the rest come from xkb_keysym_get_name()).
    constexpr Name PortableNames[]
    {
        { "Del", XKB_KEY_Delete },
        { "Esc", XKB_KEY_Escape },
        { "Ins", XKB_KEY_Insert },
        { "PgUp", XKB_KEY_Page_Up },
        { "PgDown", XKB_KEY_Page_Down },
        { "Backspace", XKB_KEY_BackSpace },
        { "Return", XKB_KEY_Return },
        { "Enter", XKB_KEY_KP_Enter },
        { "Space", XKB_KEY_space },
        { "Backtab", XKB_KEY_ISO_Left_Tab },
    };

    std::string Lower(std::string_view s) noexcept
    {
        std::string out { s };
        std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c){ return std::tolower(c); });
        return out;
    }

    std::string_view Trim(std::string_view s) noexcept
    {
        while (!s.empty() && std::isspace((unsigned char)s.front())) s.remove_prefix(1);
        while (!s.empty() && std::isspace((unsigned char)s.back())) s.remove_suffix(1);
        return s;
    }

    // Decodes a single UTF-8 code point that spans the whole of @p s (0 otherwise).
    UInt32 SingleCodePoint(std::string_view s) noexcept
    {
        if (s.empty())
            return 0;

        const auto *b { reinterpret_cast<const unsigned char*>(s.data()) };
        UInt32 cp;
        size_t len;

        if (b[0] < 0x80)                { cp = b[0];        len = 1; }
        else if ((b[0] & 0xE0) == 0xC0) { cp = b[0] & 0x1F; len = 2; }
        else if ((b[0] & 0xF0) == 0xE0) { cp = b[0] & 0x0F; len = 3; }
        else if ((b[0] & 0xF8) == 0xF0) { cp = b[0] & 0x07; len = 4; }
        else return 0;

        if (s.size() != len)
            return 0;

        for (size_t i = 1; i < len; i++)
        {
            if ((b[i] & 0xC0) != 0x80)
                return 0;
            cp = (cp << 6) | (b[i] & 0x3F);
        }

        return cp;
    }

    UInt32 ParseKey(std::string_view text) noexcept
    {
        if (text.empty())
            return 0;

        // A modifier alone ("⌃") isn't a key
        for (const auto &g : ModifierGlyphs)
            if (text == g.text)
                return 0;

        for (const auto &g : KeyGlyphs)
            if (text == g.text)
                return g.value;

        const std::string lower { Lower(text) };

        for (const auto &a : KeyAliases)
            if (lower == a.name)
                return a.value;

        // A single character ("N", "+", ",", "ñ")
        if (const UInt32 cp { SingleCodePoint(text) }; cp != 0)
        {
            if (cp >= 0x20 && cp < 0x7F && std::isalpha((int)cp))
                return XKB_KEY_a + UInt32(std::tolower((int)cp) - 'a');

            if (const xkb_keysym_t sym { xkb_utf32_to_keysym(cp) }; sym != XKB_KEY_NoSymbol)
                return xkb_keysym_to_lower(sym);
        }

        // An XKB name ("F2", "Delete", "KP_Add")
        const std::string name { text };
        xkb_keysym_t sym { xkb_keysym_from_name(name.c_str(), XKB_KEYSYM_NO_FLAGS) };

        if (sym == XKB_KEY_NoSymbol)
            sym = xkb_keysym_from_name(name.c_str(), XKB_KEYSYM_CASE_INSENSITIVE);

        return sym == XKB_KEY_NoSymbol ? 0 : xkb_keysym_to_lower(sym);
    }
}

HNShortcut::HNShortcut(UInt32 modifiers, UInt32 key) noexcept :
    modifiers(key == 0 ? 0 : modifiers & ModifiersMask),
    key(key == 0 ? 0 : xkb_keysym_to_lower(key))
{}

HNShortcut HNShortcut::FromString(std::string_view text) noexcept
{
    text = Trim(text);

    if (text.empty())
        return {};

    UInt32 mods { 0 };

    while (!text.empty())
    {
        bool stripped { false };

        // A modifier symbol, as long as something follows it ("⌃" alone isn't a shortcut)
        for (const auto &g : ModifierGlyphs)
        {
            const size_t len { std::strlen(g.text) };

            if (text.size() > len && text.substr(0, len) == g.text)
            {
                mods |= g.value;
                text.remove_prefix(len);
                text = Trim(text);

                // Mixed styles: "⌃+N"
                if (text.size() > 1 && text.front() == '+')
                    text.remove_prefix(1);

                stripped = true;
                break;
            }
        }

        if (stripped)
            continue;

        // A modifier name followed by '+' and something else ("Ctrl+..."; "Ctrl++" is Ctrl and plus)
        const size_t plus { text.find('+') };

        if (plus != std::string_view::npos && plus > 0 && plus + 1 < text.size())
        {
            const std::string name { Lower(Trim(text.substr(0, plus))) };

            for (const auto &m : ModifierNames)
            {
                if (name == m.name)
                {
                    mods |= m.value;
                    text.remove_prefix(plus + 1);
                    stripped = true;
                    break;
                }
            }
        }

        if (!stripped)
            break;
    }

    const UInt32 key { ParseKey(Trim(text)) };

    if (key == 0)
        return {};

    return HNShortcut(mods, key);
}

std::string HNShortcut::keyLabel() const noexcept
{
    if (empty())
        return {};

    if (key == XKB_KEY_space)
        return "Space";

    for (const auto &g : KeyGlyphs)
        if (g.value == key)
            return g.text;

    // Function keys and other named keys without a symbol ("F2", "Insert")
    if ((key >= XKB_KEY_F1 && key <= XKB_KEY_F35) || key == XKB_KEY_Insert || key == XKB_KEY_Print)
    {
        char name[64];
        xkb_keysym_get_name(key, name, sizeof(name));
        return name;
    }

    // A character: shown in upper case ("N", "Ñ", ",")
    const UInt32 upper { xkb_keysym_to_upper(key) };
    char utf8[8] {};

    if (xkb_keysym_to_utf8(upper, utf8, sizeof(utf8)) > 1 && (unsigned char)utf8[0] >= 0x20)
        return utf8;

    char name[64];
    xkb_keysym_get_name(key, name, sizeof(name));
    return name;
}

std::string HNShortcut::toSymbols() const noexcept
{
    if (empty())
        return {};

    std::string s;
    if (has(Ctrl))  s += "⌃";
    if (has(Alt))   s += "⌥";
    if (has(Shift)) s += "⇧";
    if (has(Super)) s += "⌘";
    return s + keyLabel();
}

std::string HNShortcut::toString() const noexcept
{
    if (empty())
        return {};

    std::string s;
    if (has(Ctrl))  s += "Ctrl+";
    if (has(Alt))   s += "Alt+";
    if (has(Shift)) s += "Shift+";
    if (has(Super)) s += "Super+";

    for (const auto &n : PortableNames)
        if (n.value == key)
            return s + n.name;

    if (key >= XKB_KEY_a && key <= XKB_KEY_z)
        return s + char('A' + (key - XKB_KEY_a));

    // A printable character ("+", ",", "Ñ")
    const UInt32 upper { xkb_keysym_to_upper(key) };
    char utf8[8] {};

    if (xkb_keysym_to_utf8(upper, utf8, sizeof(utf8)) > 1 && (unsigned char)utf8[0] > 0x20 && utf8[0] != 0x7F)
        return s + utf8;

    char name[64];
    xkb_keysym_get_name(key, name, sizeof(name));
    return s + name;
}
