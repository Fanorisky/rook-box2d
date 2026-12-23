# rook-box2d

Simulate rigid bodies in [Rook](https://github.com/Fanorisky/RookLang) using the [pinned Box2D 3.1.1 sources](NOTICE.md). The C++ adapter exports a C ABI and requires no engine, renderer or system Box2D library.

```text
import box2d as physics
fn main() {
    let scene = physics.world(0.0, -10.0)
    let ball = physics.body(scene, 0.0, 5.0, true)
    physics.circle(ball, 0.5, 1.0, 0.2)
    physics.step(scene, 1.0 / 60.0, 4)
    print(physics.y(ball))
    physics.destroyBody(ball)
    physics.close(scene)
}
```

Use metres, seconds and radians. The last `body` argument selects dynamic (true) or static (false). `circle` takes a radius, `box` takes half extents, and both take density and restitution. Shapes belong to the body. Set initial velocity with `setVelocity`. Read the transform with `x`, `y` and `angle`. Use fixed steps of up to 0.1 seconds with 1–16 substeps. Close bodies before their world. Invalid inputs, stale handles and closing a world with active children raise runtime errors.

The [consumer](tests/main.rook) checks gravity, floor contact, child lifetime and repeated world creation. The [Castrel game](https://github.com/Fanorisky/CastrelEngine/tree/main/examples/physics) drives this [same API](src/lib.rook) from a fixed update loop using Castrel's own frame adapter. The binding never accesses engine objects.

## Install and test

Use a Rook SDK with [native plugin support](https://github.com/Fanorisky/RookLang/blob/main/docs/plugins.md). The consumer needs CMake, Ninja, C17 and C++20. From an application directory, add this library and import it as shown above. Review native code before authorizing compilation or loading. Native code has process privileges.

```sh
rook add Fanorisky/rook-box2d
rook install --frozen
rook run --trust-plugins
rook build --native --trust-plugins
```

For a standalone build, extract the [public plugin SDK](https://github.com/Fanorisky/CastleVM/releases) and set `SDK` to its absolute directory. To run the entire suite, also put the matching standalone Rook SDK on `PATH`. Run these commands from this repository, with build output outside the source tree.

```sh
cmake -S . -B ../box2d-build -G Ninja -DCMAKE_PREFIX_PATH="$SDK" -DCMAKE_BUILD_TYPE=Release
cmake --build ../box2d-build
python3 tests/verify.py --sdk "$SDK"
```

Use `-DROOK_LINK_STATIC=ON` for a static archive. The suite compares independently loaded RBC and C11 with a fresh packaged VM consumer and static native build. CI uses pinned release archives without a sibling source checkout. See [CI](https://github.com/Fanorisky/rook-box2d/actions) and the [release notes](https://github.com/Fanorisky/rook-box2d/releases) for verified targets. Android API 28 and Web use build-time linking. Windows refers to Cygwin x86_64.

Binary downloads contain the independently tested shared and static libraries for one target, along with the bindings and licenses. To load one explicitly, pass its file in `lib` to `castlevm demo.rbc --trust-plugins --plugin PATH`. Use the source package for `rook add`. The binary archive's manifest describes the matching source package. Run `tests/verify.py` with `--dist ../artifacts` to reproduce the archive. CI tests the stable public plugin SDK against the earliest compatible Rook toolchain.

Original code is [MIT licensed](LICENSE).
