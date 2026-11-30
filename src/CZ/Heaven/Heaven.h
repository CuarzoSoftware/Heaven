#ifndef HEAVEN_H
#define HEAVEN_H

namespace CZ
{
    struct HNShortcut;
    struct HNIconPixels;

    namespace HNBarAPI
    {
        struct HNIface;
        struct HNEvent;
        class HNBar;
        class HNClient;
        class HNCompositor;
        class HNObject;
        class HNTopbar;
        class HNMenu;
        class HNAction;
        class HNToggle;
        class HNDivider;

        class HNWithTitle;
        class HNWithIcon;
        class HNWithParent;
        class HNWithChildren;
        class HNWithShortcut;
        class HNWithEnabled;
        class HNWithVisible;
    }

    namespace HNCompositorAPI
    {
        struct HNIface;
        class HNCompositor;
    }

    namespace HNClientAPI
    {
        struct HNIface;
        class HNClient;
        class HNObject;
        class HNTopbar;
        class HNMenu;
        class HNAction;
        class HNToggle;
        class HNDivider;

        class HNWithTitle;
        class HNWithIcon;
        class HNWithParent;
        class HNWithChildren;
        class HNWithShortcut;
        class HNWithEnabled;
        class HNWithVisible;
    }
};

#endif // HEAVEN_H
