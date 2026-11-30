#ifndef HNTOGGLE_H
#define HNTOGGLE_H

#include <CZ/Heaven/Bar/HNObject.h>
#include <CZ/Heaven/Bar/HNWithTitle.h>
#include <CZ/Heaven/Bar/HNWithIcon.h>
#include <CZ/Heaven/Bar/HNWithShortcut.h>
#include <CZ/Heaven/Bar/HNWithParent.h>
#include <CZ/Heaven/Bar/HNWithEnabled.h>
#include <CZ/Heaven/Bar/HNWithVisible.h>

/**
 * @brief Clickable item with a checked/unchecked/mixed state displayed in the bar.
 *
 * In addition to the title, icon, shortcut and enabled state, a toggle carries
 * a state and a style (check mark or radio button) controlled by the owning
 * client.
 */
class CZ::HNBarAPI::HNToggle :
    public HNObject,
    public HNWithTitle,
    public HNWithIcon,
    public HNWithShortcut,
    public HNWithEnabled,
    public HNWithVisible,
    public HNWithParent
{
public:
    /// How the state is drawn.
    enum class Style : UInt32
    {
        Check, ///< A check mark (default).
        Radio  ///< A radio button: one of a set of exclusive options.
    };

    /// The toggle state.
    enum class State : UInt32
    {
        Off,  ///< Unchecked (default).
        On,   ///< Checked.
        Mixed ///< Partially checked.
    };

    /**
     * @brief Returns whether the toggle is checked.
     *
     * @return true if state() is State::On (false for State::Mixed).
     */
    bool checked() const noexcept { return m_state == State::On; }

    /// Returns the current state.
    State state() const noexcept { return m_state; }

    /// Returns how the state should be drawn.
    Style style() const noexcept { return m_style; }

    /// Whether a raw value received over D-Bus is a valid State.
    static bool IsValidState(UInt32 state) noexcept { return state <= (UInt32)State::Mixed; }

    /// Whether a raw value received over D-Bus is a valid Style.
    static bool IsValidStyle(UInt32 style) noexcept { return style <= (UInt32)Style::Radio; }

private:
    friend class HNClient;
    HNToggle(UInt32 id) noexcept :
        HNObject(id, Toggle) {}
    State m_state { State::Off };
    Style m_style { Style::Check };
};

#endif // HNTOGGLE_H
