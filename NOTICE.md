# Box2D provenance

`native/vendor/box2d` contains the unmodified public headers, C sources, internal headers and [MIT license](native/vendor/box2d/LICENSE) from [Box2D 3.1.1](https://github.com/erincatto/box2d/releases/tag/v3.1.1), copyright Erin Catto. The SHA-256 of the [upstream tarball](https://codeload.github.com/erincatto/box2d/tar.gz/refs/tags/v3.1.1) is `fb6ef914b50f4312d7d921a600eabc12318bb3c55a0b8c0b90608fa4488ef2e4`. The package pins the selected directory content separately in `rook.json`.

The binding builds the portable scalar path with `BOX2D_DISABLE_SIMD`. Keep the Box2D license with any redistributed source or binary.
