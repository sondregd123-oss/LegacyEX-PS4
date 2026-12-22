PS4 versions of the renderer's shaders (`PcRendererShaders.cpp`), written in the GLSL subset that
PS4GL_GNM's offline compiler (`source/vendor/ps4gl/tools/shadersbC.py`) understands. The build
compiles them to `.sb` binaries and links them into the game; the renderer loads them with
`glShaderBinary`.

Rules of the subset:
- helper functions take everything as parameters (no uniforms, inputs or textures inside them);
- swizzles use `xyzw` only;
- no uniform blocks: `vr`, `br` and `pr` are plain uniform arrays the renderer fills;
- vertex shaders can't read textures, so the lightmap is sampled in the pixel shader from
  `vLight` (xy = coordinates, z = 1 to apply it);
- vertex shaders output `vColour`, `vTex` and `vLight`, in that order.
- prefer `cond ? a : b` over `if/else` with texture reads in both branches: the else branch
  compiles to `s_andn2_saveexec_b64`, which the shadPS4 emulator can't translate yet.
