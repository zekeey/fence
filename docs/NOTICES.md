# Dependencies and sources

All game-specific source, model profiles, mesh construction, shaders, audio synthesis and result fixtures were created for this repository. The original supplied design brief is preserved in Git. The current brief incorporates the subsequent changes to movement and duel rules. The reference photographs linked in the visual sheet are external and are not included as game assets. No project-wide redistribution licence has been chosen.

The Misura Mac build uses Godot 4.8 stable (6b1d9928d) with its matching macOS template, Apple Clang 21 and libc++. The C interface header remains from Godot 4.7.2. Godot's [MIT licence](../game/notices/Godot-LICENSE.txt) and [third-party notices](../game/notices/Godot-COPYRIGHT.txt) accompany the game.

## Original 0.1.0 dependencies

| Component | Version used | Terms and location |
| --- | --- | --- |
| Godot editor, runtime and official templates | 4.7.2 stable, ed1daf0bf | [MIT licence and third-party notices](https://godotengine.org/license/). The engine licence is also preserved at the top of the generated GDExtension header. |
| C extension ABI | Godot 4.7.2 | `native/bridge/gdextension_interface.h`, generated with `godot --headless --dump-gdextension-interface`. The include file retains Godot's MIT notice. |
| Cormorant Garamond | 4.001, regular | SIL OFL 1.1 in `game/art/fonts/cormorant-garamond-license.txt` |
| DM Sans | 4.004, regular and bold | SIL OFL 1.1 in `game/art/fonts/dm-sans-license.txt` |
| DM Mono | 1.000, regular | SIL OFL 1.1 in `game/art/fonts/dm-mono-license.txt` |
| GCC and libstdc++ | 14.2.0, Linux | GCC GPLv3 with runtime library exception for applicable runtime components. Used for Linux tests and extension. |
| Zig cross toolchain | 0.14.1 | MIT. Clang and libc++ use Apache 2.0 with LLVM exceptions. See [Zig](https://ziglang.org/) and [LLVM notices](https://llvm.org/LICENSE.txt). |
| FFmpeg | 7.1.6, Debian libx264 build | GPL-enabled build, used to encode silent, unretouched frame sequences. Not bundled. |
| Test and audit scripting | Python 3.12.16 | PSF licence. Standard library only. |
| Git | 2.56.1 | GPLv2. Used for version control and the bundle. |

Official templates were obtained from the [4.7.2 release](https://github.com/godotengine/godot-builds/releases/tag/4.7.2-stable). The downloaded standard template pack matched the publisher's SHA-512 list.

```
ca4d71c4d7b81dfc15d1a98baa07534aa95b03fdda78a0075b06672e1648d2e5f40980c9adc28d23e1b92e732ee7bf3461997aa804af74ec2fcd7a93ccb84079
```
