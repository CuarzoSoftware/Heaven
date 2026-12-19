<img style="position:relative;margin:0px;padding:0;top:40px" src="https://ehopperdietzel.github.io/img/heaven.png" width="104"/>
<h1 style="margin-top:0px;padding-top:0px">Heaven</h1>

<p align="left">
  <a href="https://github.com/CuarzoSoftware/Heaven/blob/main/LICENSE">
    <img src="https://img.shields.io/badge/license-LGPLv2.1-blue.svg" alt="Heaven is released under the LGPLv2.1 license." />
  </a>
  <a href="https://github.com/CuarzoSoftware/Heaven">
    <img src="https://img.shields.io/badge/version-0.1.0-brightgreen" alt="Current Heaven version." />
  </a>
</p>

> This project is part of the [Cuarzo Framework](https://cuarzosoftware.github.io/CuarzoSoftware/). Follow the instructions there to build and install it.

**C++ global-menu library for Wayland sessions.**

Heaven lets Wayland clients export their application menus (à la macOS) to a
single _global menu_ application, and lets the compositor decide whose menu is
shown. All inter-process communication happens over the **D-Bus session bus**;
the objects and their properties are mirrored on both ends.

The project builds three independent libraries on top of
[`cz-core`](https://github.com/CuarzoSoftware):

| Library                  | pkg-config             | Used by                     | Role                                                                  |
| ------------------------ | ---------------------- | --------------------------- | --------------------------------------------------------------------- |
| **cz-heaven-bar**        | `cz-heaven-bar`        | the global-menu application | Receives and mirrors the menus of every client; delivers clicks back. |
| **cz-heaven-client**     | `cz-heaven-client`     | ordinary Wayland apps       | Publishes the app's menu tree and reacts to clicks.                   |
| **cz-heaven-compositor** | `cz-heaven-compositor` | the Wayland compositor      | Authenticates clients and tells the bar which one is active.          |

Everything lives under the `CZ::Bar`, `CZ::Client` and `CZ::Compositor`
namespaces respectively.

---

## Architecture

```
                    ┌──────────────────────┐
                    │   Compositor (comp)   │
                    │  cz-heaven-compositor │
                    └──────────┬───────────┘
          RegisterClient(token)│  ▲          │ SetActiveClient(dbusId)
                               │  │          ▼
        ┌───────────────┐      │  │      ┌───────────────────────┐
        │    Client     │──────┘  └──────│         Bar           │
        │ cz-heaven-    │  RegisterClient │   cz-heaven-bar       │
        │   client      │  CreateObject   │  (global menu app)    │
        │               │  SetObject*     │                       │
        │               │  Commit …       │                       │
        │               │◀────────────────│  ObjectClicked(id)    │
        └───────────────┘                 └───────────────────────┘
```

- The **compositor** hands each client a private token through a Wayland
  protocol (out of scope for this project). The client sends that token back
  over D-Bus so the compositor can map the client's `wl_client` to its D-Bus
  unique name. The compositor then tells the bar which D-Bus id is active
  (or an empty string when none is).
- The **client** describes its menu as a tree of objects and pushes the changes
  to the bar. The bar buffers every change and only applies them — notifying
  its user — when the client calls `commit()`.
- The **bar** renders the active client's menu and calls `HNObject::click()`
  when the user activates an item; the click is delivered back to the owning
  client.

### Active top bar

The compositor decides which _client_ is active. The client itself decides
which of _its own_ top bars should be displayed (e.g. the one belonging to the
focused window) via `HNClient::setActiveTopbar()`.

---

## Object model

A menu is a tree of objects. Each object has an immutable role:

| Object      | Can host children | Properties                                              |
| ----------- | ----------------- | ------------------------------------------------------- |
| **Topbar**  | yes (menus only)  | —                                                       |
| **Menu**    | yes               | title, icon, enabled, visible                           |
| **Action**  | no                | title, icon, shortcut, enabled, visible                 |
| **Toggle**  | no                | title, icon, shortcut, enabled, visible, state, style   |
| **Divider** | no                | title, visible                                          |

Properties are provided through the `HNWith*` mixin interfaces
(`HNWithTitle`, `HNWithIcon`, `HNWithShortcut`, `HNWithEnabled`,
`HNWithVisible`, `HNWithParent`, `HNWithChildren`). Only **menus** may be nested
inside a **topbar**; cycles are rejected.

- **Shortcuts** are structured (`HNShortcut`: modifier flags plus an XKB keysym),
  never display text, so each bar renders them its own way (`toSymbols()` gives
  "⌃⇧N", `toString()` gives "Ctrl+Shift+N"). Strings in either form are parsed
  implicitly, so `HNAction::Make("Quit", "", "Ctrl+Q")` still works. In symbols,
  ⌃ is Ctrl and ⌘ is Super (Meta).
- **Icons** are a freedesktop icon name and/or pixels (`HNIconPixels`:
  premultiplied ARGB32, at most 256×256) for artwork that isn't in the theme.
  Bars show the pixels when both are set.
- **Visible**: hidden objects keep their place and children; the bar just
  doesn't show them.
- **Toggles** have a state (`Off`, `On` or `Mixed`) and a style (`Check` or
  `Radio`). Radio toggles have no group: the client keeps one of them checked.

### Menus shown on demand

Right before showing a menu, the bar calls `HNMenu::aboutToShow()`. The client
gets `HNMenu::onAboutToShow`, can add, remove or update items, and its changes
are committed automatically before it replies. The bar shows the menu once the
reply arrives (or after a short timeout, so a hung client can't block it), so
menus such as "Open Recent" can be filled only when needed, without flicker.
`HNMenu::closed()` / `onClosed` tells the client the menu was closed.

### Activation tokens

Clicks (`HNObject::click()`) and the app-menu actions (About, Settings, Quit)
carry an xdg-activation token the bar creates from the user's click or key
press. While the client's signal is emitted, `HNClient::activationToken()`
returns it, so the client can focus the window it opens in response, which the
compositor would otherwise refuse because the input went to the bar.

---

## The commit model

On the client side nothing is sent until the first `commit()`. This lets an
application build its whole menu atomically. After the first commit, individual
property changes are streamed to the bar as they happen, and each subsequent
`commit()` tells the bar to apply the batch.

The bar stores every change in a per-client buffer and processes the buffer
(emitting its signals) only when it receives a `Commit`.

### Reconnection

If the bar disappears and later comes back, the client automatically
re-registers and **re-sends its entire state** — every object, all properties
and the full parent/child hierarchy — while keeping the client-side object
memory intact. Object ids are only reused after the bar acknowledges their
destruction.

---

## D-Bus interface

All names are on the session bus.

**`org.cuarzo.HeavenBar`** — `/org/cuarzo/HeavenBar`

| Method                                   | Signature                                         | Caller     |
| ---------------------------------------- | ------------------------------------------------- | ---------- |
| `SetActiveClient`                        | `suuuss → b`                                      | compositor |
| `RegisterClient`                         | `→ b`                                             | client     |
| `SetClientName`                          | `s`                                               | client     |
| `SetClientTopbar`                        | `u`                                               | client     |
| `CreateObject`                           | `uu` (id, type)                                   | client     |
| `DestroyObject`                          | `u → u` (id, acked id)                            | client     |
| `SetObjectTitle` / `SetObjectIcon`       | `us`                                              | client     |
| `SetObjectIconFlat`                      | `ub`                                              | client     |
| `SetObjectIconPixels`                    | `uuuay` (id, width, height, ARGB32; empty = none) | client     |
| `SetObjectShortcut`                      | `uuu` (id, modifiers, keysym; 0 = none)           | client     |
| `SetObjectEnabled` / `SetObjectVisible`  | `ub`                                              | client     |
| `SetToggleState`                         | `uu` (id, 0 off / 1 on / 2 mixed)                 | client     |
| `SetToggleStyle`                         | `uu` (id, 0 check / 1 radio)                      | client     |
| `SetObjectParent`                        | `uu` (id, parent id; 0 = detach)                  | client     |
| `InsertObjectBefore`                     | `uu` (id, sibling id; 0 = append)                 | client     |
| `Commit`                                 | —                                                 | client     |

**`org.cuarzo.HeavenCompositor`** — `/org/cuarzo/HeavenCompositor`

| Method           | Signature   | Caller |
| ---------------- | ----------- | ------ |
| `RegisterClient` | `s` (token) | client |

**`org.cuarzo.HeavenClient`** — `/org/cuarzo/HeavenClient`

| Method                          | Signature                                        | Caller |
| ------------------------------- | ------------------------------------------------ | ------ |
| `ObjectClicked`                 | `us` (object id, activation token; "" = none)    | bar    |
| `MenuAboutToShow`               | `u` (menu id), replied after the client commits  | bar    |
| `MenuClosed`                    | `u` (menu id)                                    | bar    |
| `About` / `Settings` / `Quit`   | `s` (activation token; "" = none)                | bar    |

Presence of each peer is tracked with `NameOwnerChanged` matches, which is what
drives the reconnection logic.

---

## Building

Requires a C++20 compiler, Meson, and the `cz-core`, `xkbcommon` and
`libsystemd` (or `elogind`/`basu`) development packages.

```sh
meson setup builddir
ninja -C builddir
sudo ninja -C builddir install
```

This produces the three shared libraries, their pkg-config files, and the
example programs under `builddir/examples/`.

---

## Usage

A `CZCore` instance must exist before creating any Heaven object, and the
program must run its event loop (`core->dispatch()`).

### Client

```cpp
auto core   = CZCore::GetOrMake();
auto client = CZ::Client::HNClient::GetOrMake();

auto topbar = CZ::Client::HNTopbar::Make();
auto file   = CZ::Client::HNMenu::Make("File", "", "", true, topbar.get());
auto quit   = CZ::Client::HNAction::Make("Quit", "application-exit", "Ctrl+Q", true, file.get());

quit->onClicked.subscribe(quit.get(), [](auto*){ /* quit the app */ });

client->setName("My App");
client->setActiveTopbar(topbar.get());
client->setPrivateHandle(handleFromCompositor); // received via a Wayland protocol
client->commit();

while (core->dispatch() >= 0) {}
```

Keep the returned `shared_ptr`s alive: destroying the last reference removes the
object (and notifies the bar).

### Bar

```cpp
auto bar = CZ::Bar::HNBar::GetOrMake();

bar->onObjectCreated.subscribe(bar.get(), [](CZ::Bar::HNObject *o){ /* … */ });
bar->onActiveClientChanged.subscribe(bar.get(), [](CZ::Bar::HNBar *b){ /* redraw */ });
// call obj->click() when the user activates an item
```

### Compositor

```cpp
auto comp = CZ::Compositor::HNCompositor::GetOrMake();

comp->onClientRegistered.subscribe(comp.get(),
    [comp = comp.get()](const char *handle, const char *dbusId){
        // map `handle` to the matching wl_client, then:
        comp->setActiveClient(dbusId);
    });
```

Complete, runnable versions of the three programs live in
[`examples/`](examples/). To try them on an isolated bus:

```sh
export LD_LIBRARY_PATH=$PWD/builddir:/usr/local/lib64
dbus-run-session -- sh -c '
  builddir/examples/compositor/cz-heaven-compositor-example &
  builddir/examples/bar/cz-heaven-bar-example &
  builddir/examples/client/cz-heaven-client-example'
```

Set `CZ_HEAVEN_{BAR,CLIENT,COMPOSITOR}_LOG_LEVEL` (0–6) to control logging.

---

## API documentation

Every public class and method is documented with Doxygen. Generate the HTML
reference (output goes to `docs/`) with:

```sh
cd doxygen
doxygen Doxyfile
```

Or check the [online documentation](https://cuarzosoftware.github.io/Heaven/annotated.html).

---

## License

See [LICENSE](LICENSE).
