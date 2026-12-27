# HelloPlugin

Reference plugin of WaspEngine. It registers the editor tool `Hello Tool`, which logs every five
seconds, and logs its own load/unload lifecycle in the console. See
[Docs/Plugins.md](../../Docs/Plugins.md) for the full plugin documentation.

## Build

From the repository root (Clang, Linux):

```bash
clang++ -std=c++20 -shared -fPIC -o Build/Debug/Plugins/libHelloPlugin.so Samples/HelloPlugin/HelloPlugin.cpp \
  -ISources/WpAudio/include -ISources/WpCore/include -ISources/WpDebug/include \
  -ISources/WpEditor/include -ISources/WpMaths/include -ISources/WpPhysics/include \
  -ISources/WpRendering/include -ISources/WpTools/include -ISources/WpUI/include \
  -ISources/WpWindowing/include \
  -Ipremake/SDL3/linux -IDependencies/SDL3-3.2.30/include \
  -IDependencies/Vulkan-Headers-1.4.372/include -IDependencies/ImGui-1.92.7/include \
  -DLUA_SCRIPTING
```

The plugin does not link any engine library: the symbols are resolved from the editor executable,
which is linked with `-rdynamic`.

## Use

1. Start the editor (`Build/Debug/Wasp`).
2. Open `Plugins > Plugin Manager`.
3. Press `Rescan plugins folder`: `Hello Plugin` is listed as `Discovered`.
4. Press `Load` (and check `Load on startup` to keep it loaded on the next start).
5. The console shows `[HelloPlugin] ...` messages and the tool ticks once per frame.
