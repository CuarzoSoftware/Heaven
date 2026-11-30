#ifndef HNTOGGLE_H
#define HNTOGGLE_H

#include <CZ/Heaven/Client/HNObject.h>
#include <CZ/Heaven/Client/HNWithParent.h>
#include <CZ/Heaven/Client/HNWithTitle.h>
#include <CZ/Heaven/Client/HNWithIcon.h>
#include <CZ/Heaven/Client/HNWithShortcut.h>
#include <CZ/Heaven/Client/HNWithEnabled.h>
#include <CZ/Heaven/Client/HNWithVisible.h>

/**
 * @brief Clickable item with a checked/unchecked/mixed state created by a client.
 *
 * As with actions, clicks arrive through HNObject::onClicked. The client is
 * responsible for updating the state (typically toggling it) in response and
 * committing the change.
 *
 * A toggle is drawn as a check mark (Style::Check) or as a radio button
 * (Style::Radio). Radio toggles have no group: the client keeps only one of
 * them checked among the ones it considers a group (usually the ones between
 * two dividers), like macOS does.
 */
class CZ::HNClientAPI::HNToggle :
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
        Mixed ///< Partially checked (e.g. a setting that applies to some of the selected items only).
    };

    /**
     * @brief Creates a new toggle and applies the given initial properties.
     *
     * @param title    Initial title.
     * @param icon     Initial icon name.
     * @param shortcut Initial keyboard shortcut.
     * @param checked  Initial checked state.
     * @param enabled  Initial enabled state.
     * @param parent   Object to attach this toggle to, or nullptr.
     * @return Shared pointer to the new toggle, or nullptr on failure.
     */
    static std::shared_ptr<HNToggle> Make(
        const std::string &title = "",
        const std::string &icon = "",
        const HNShortcut &shortcut = {},
        bool checked = false,
        bool enabled = true,
        HNObject *parent = nullptr) noexcept;

    /**
     * @brief Updates the checked state and notifies the bar.
     *
     * Same as setState(checked ? State::On : State::Off).
     *
     * @param checked New checked state.
     */
    void setChecked(bool checked) noexcept { setState(checked ? State::On : State::Off); }

    /**
     * @brief Returns whether the toggle is checked.
     *
     * @return true if state() is State::On (false for State::Mixed).
     */
    bool checked() const noexcept { return m_state == State::On; }

    /**
     * @brief Updates the state and notifies the bar.
     *
     * @param state New state.
     */
    void setState(State state) noexcept;

    /// Returns the current state.
    State state() const noexcept { return m_state; }

    /**
     * @brief Sets how the state is drawn and notifies the bar.
     *
     * @param style Check mark (default) or radio button.
     */
    void setStyle(Style style) noexcept;

    /// Returns how the state is drawn.
    Style style() const noexcept { return m_style; }

private:
    HNToggle(std::shared_ptr<HNClient> client, UInt32 id) noexcept :
        HNObject(client, id, Type::Toggle) {}
    State m_state { State::Off };
    Style m_style { Style::Check };
};

#endif // HNTOGGLE_H
