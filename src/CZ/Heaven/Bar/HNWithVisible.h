#ifndef HNWITHVISIBLE_H
#define HNWITHVISIBLE_H

#include <CZ/Heaven/Heaven.h>

/**
 * @brief Mixin interface for objects the client can hide without destroying them.
 *
 * Hidden objects keep their place in the hierarchy but must not be shown (nor
 * taken into account when deciding, e.g., whether a divider is at an edge).
 */
class CZ::HNBarAPI::HNWithVisible
{
public:
    /**
     * @brief Returns whether the object should be shown.
     *
     * @return true if visible (default), false if hidden by the client.
     */
    bool visible() const noexcept { return m_visible; }

    /**
     * @brief Virtual destructor.
     *
     * Declared virtual so this mixin is polymorphic, enabling safe
     * cross-casts (via dynamic_cast) between the different base subobjects
     * of a concrete object.
     */
    virtual ~HNWithVisible() noexcept = default;

protected:
    friend class HNClient;
    bool m_visible { true };
};

#endif // HNWITHVISIBLE_H
