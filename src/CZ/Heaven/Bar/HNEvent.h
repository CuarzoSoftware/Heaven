#ifndef HNEVENT_H
#define HNEVENT_H

#include <CZ/Heaven/Bar/HNObject.h>
#include <CZ/Heaven/HNShortcut.h>
#include <CZ/Heaven/HNIconPixels.h>
#include <string>

namespace CZ
{
namespace HNBarAPI
{
    struct HNEvent
    {
        enum Type
        {
            ClientNameChanged,
            ClientTopbarChanged,
            ObjectCreated,
            ObjectDestroyed,
            ObjectTitleChanged,
            ObjectParentChanged,
            ObjectInsertedBefore,
            ObjectIconChanged,
            ObjectIconFlatChanged,
            ObjectIconPixelsChanged,
            ObjectEnabledChanged,
            ObjectVisibleChanged,
            ObjectShortcutChanged,
            ToggleStateChanged,
            ToggleStyleChanged
        };

        HNEvent(Type type) noexcept :
            type(type) {}
        virtual ~HNEvent() = default;
        Type type;
    };

    struct HNClientNameChangedEvent : public HNEvent
    {
        HNClientNameChangedEvent(std::string name) noexcept :
            HNEvent(ClientNameChanged),
            name(name) {}
        std::string name;
    };

    struct HNClientTopbarChangedEvent : public HNEvent
    {
        HNClientTopbarChangedEvent(UInt32 topbarId) noexcept :
            HNEvent(ClientTopbarChanged),
            topbarId(topbarId) {}
        UInt32 topbarId;
    };

    struct HNObjectCreatedEvent : public HNEvent
    {
        HNObjectCreatedEvent(UInt32 objectId, HNObject::Type objectType) noexcept :
            HNEvent(ObjectCreated),
            objectId(objectId),
            objectType(objectType) {}
        UInt32 objectId;
        HNObject::Type objectType;
    };

    struct HNObjectDestroyedEvent : public HNEvent
    {
        HNObjectDestroyedEvent(UInt32 objectId) noexcept :
            HNEvent(ObjectDestroyed),
            objectId(objectId) {}
        UInt32 objectId;
    };

    struct HNObjectTitleChangedEvent : public HNEvent
    {
        HNObjectTitleChangedEvent(UInt32 objectId, std::string title) noexcept :
            HNEvent(ObjectTitleChanged),
            objectId(objectId),
            title(title) {}
        UInt32 objectId;
        std::string title;
    };

    struct HNObjectParentChangedEvent : public HNEvent
    {
        HNObjectParentChangedEvent(UInt32 objectId, UInt32 parentId) noexcept :
            HNEvent(ObjectParentChanged),
            objectId(objectId),
            parentId(parentId) {}
        UInt32 objectId;
        UInt32 parentId;
    };

    struct HNObjectInsertedBeforeEvent : public HNEvent
    {
        HNObjectInsertedBeforeEvent(UInt32 objectId, UInt32 siblingId) noexcept :
            HNEvent(ObjectInsertedBefore),
            objectId(objectId),
            siblingId(siblingId) {}
        UInt32 objectId;
        UInt32 siblingId;
    };

    struct HNObjectIconChangedEvent : public HNEvent
    {
        HNObjectIconChangedEvent(UInt32 objectId, std::string icon) noexcept :
            HNEvent(ObjectIconChanged),
            objectId(objectId),
            icon(icon) {}
        UInt32 objectId;
        std::string icon;
    };

    struct HNObjectIconFlatChangedEvent : public HNEvent
    {
        HNObjectIconFlatChangedEvent(UInt32 objectId, bool isFlat) noexcept :
            HNEvent(ObjectIconFlatChanged),
            objectId(objectId),
            isFlat(isFlat) {}
        UInt32 objectId;
        bool isFlat;
    };

    struct HNObjectIconPixelsChangedEvent : public HNEvent
    {
        HNObjectIconPixelsChangedEvent(UInt32 objectId, HNIconPixels pixels) noexcept :
            HNEvent(ObjectIconPixelsChanged),
            objectId(objectId),
            pixels(std::move(pixels)) {}
        UInt32 objectId;
        HNIconPixels pixels;
    };

    struct HNObjectVisibleChangedEvent : public HNEvent
    {
        HNObjectVisibleChangedEvent(UInt32 objectId, bool visible) noexcept :
            HNEvent(ObjectVisibleChanged),
            objectId(objectId),
            visible(visible) {}
        UInt32 objectId;
        bool visible;
    };

    struct HNObjectEnabledChangedEvent : public HNEvent
    {
        HNObjectEnabledChangedEvent(UInt32 objectId, bool enabled) noexcept :
            HNEvent(ObjectEnabledChanged),
            objectId(objectId),
            enabled(enabled) {}
        UInt32 objectId;
        bool enabled;
    };

    struct HNObjectShortcutChangedEvent : public HNEvent
    {
        HNObjectShortcutChangedEvent(UInt32 objectId, HNShortcut shortcut) noexcept :
            HNEvent(ObjectShortcutChanged),
            objectId(objectId),
            shortcut(shortcut) {}
        UInt32 objectId;
        HNShortcut shortcut;
    };

    struct HNToggleStateChangedEvent : public HNEvent
    {
        HNToggleStateChangedEvent(UInt32 objectId, UInt32 state) noexcept :
            HNEvent(ToggleStateChanged),
            objectId(objectId),
            state(state) {}
        UInt32 objectId;
        UInt32 state;
    };

    struct HNToggleStyleChangedEvent : public HNEvent
    {
        HNToggleStyleChangedEvent(UInt32 objectId, UInt32 style) noexcept :
            HNEvent(ToggleStyleChanged),
            objectId(objectId),
            style(style) {}
        UInt32 objectId;
        UInt32 style;
    };
}
}

#endif // HNEVENT_H
