# Sources of neuklear.h

[neuklear.h](../neuklear.h) in the root is packed from this folder:

- `python build.py` (or `paq.bat`, `./paq.sh`) writes it
- `python build.py --check` tells whether it is up to date
- `python build.py --platform NAME` writes `neuklear_NAME.h`: `neuklear.h` together
  with a window, see [system/README.md](system/README.md)

`src/neuklear.h` is not the same file: it has only the public declarations,
joined from `api/`, whose folders repeat those of the code (`core`, `draw`,
`font`, `ui`). A new source file has to be added to `SOURCES` in
[build.py](build.py), one for a platform to `PLATFORMS`.

[build_shaders.py](build_shaders.py) compiles the shaders of Direct3D and Vulkan in
`system/graphics`. It is needed only after a change of a shader.
