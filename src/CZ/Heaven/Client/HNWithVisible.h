#ifndef HNWITHVISIBLE_H
#define HNWITHVISIBLE_H

#include <CZ/Heaven/Heaven.h>

/**
 * @brief Mixin interface for client objects that can be hidden without being destroyed.
 *
 * A hidden object keeps its place, properties and children; the bar just doesn't show it (e.g. an
 * item only available in some contexts). Hiding is cheaper than destroying and re-creating.
 */
class CZ::HNClientAPI::HNWithVisible
{
public:
    /**
     * @brief Returns whether the object is currently shown.
     *
     * @return true if visible (default), false if hidden.
     */
    bool visible() const noexcept { return m_visible; }

    /**
     * @brief Shows or hides the object and notifies the bar.
     *
     * If the new state equals the current one, nothing is sent. Otherwise the
     * change is queued and delivered to the bar on the next commit().
     *
     * @param visible New visibility.
     */
    void setVisible(bool visible) noexcept;

    /// Virtual destructor (makes the mixin polymorphic for safe cross-casts).
    virtual ~HNWithVisible() noexcept = default;

protected:
    friend class HNClient;
    bool m_visible { true };
};

#endif // HNWITHVISIBLE_H
