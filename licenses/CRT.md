# OptiDrive CRT shaders

The Windows game with the embedded presets is distributed under the
[GNU General Public License, version 3](https://www.gnu.org/licenses/gpl-3.0.html).
The Windows ZIP includes the complete terms in `notices/GPL-3.0.txt`.
The software comes without warranty, including any implied warranty of
merchantability or fitness for a particular purpose.

The MIT license still covers the original game port, the OptiDrive code
and the separate launcher. The font and libraries retain their own notices.
The original Test Drive game files are separate and are never included.

## Presets and shader authors

- [Retro Crisis GDV-NTSC, 20260927](https://github.com/RetroCrisis/Retro-Crisis-GDV-NTSC/releases/tag/20260927)
  supplies the DOS Flat presets for 1080p, 1440p and 4K. Each size has
  High Res and Low Res settings in Clean and Dirty variants.
  [Retro Crisis license](https://github.com/RetroCrisis/Retro-Crisis-GDV-NTSC/blob/9b955e36c7df3e280c3b43ecc7dceb1b2ee8e252/LICENSE)
- The twelve [Guest shader sources](https://github.com/libretro/slang-shaders/tree/3f4b8a3570d77de3f954effe053f62e855350885/crt/shaders/guest)
  are available under GPL version 2 or later. This build uses version 3.
  The original notices credit guest(r) (2005–2025, 2018–2025 and
  2020–2025, depending on the pass) and guest(r) and Dr. Venom
  (2019–2025) for the pre-shader. See the individual source headers.
- The average luminance pass references Sp00kyFox’s ScaleFX. The
  deconvergence pass credits [ChuckNorris](https://www.shadertoy.com/view/XtK3Dz)
  for a public-domain noise function. The preset family builds on work
  by Themaister and the other Libretro shader contributors.

## Windows adaptation

On 1 January 2027, OptiDrive adapted the chain for Direct3D 11. The build
uses the original preset values and supplies its own passthrough, YIQ
modulation, filtering and decoding in `tools/crt_signals.py`. The two
horizontal responses were calibrated with synthetic input. Small pixel
differences from other implementations are possible.

`tools/crt_pack.py` specializes the inactive colour lookup to zero and
omits the unused lookup images. It separates vertex and fragment stages
and uses glslang and SPIRV-Cross to translate the shader code.
`tools/crt_compile.c` compiles the result for Shader Model 5. The game
embeds the programs and parameters. The original source files and their
notices stay intact.

## Corresponding source

See `notices/SOURCE.txt` in the Windows ZIP for the exact OptiDrive
revision and download locations. In that revision, follow **Optional CRT
shaders on Windows** in `REFERENCE.md`. The source includes the game,
launcher, build scripts and the Windows shader implementation.
`tools/prepare_crt.py` lists the original input locations and checksums
and retrieves the matching presets, shader files and license.

When distributing a shader build, keep the license, credits and matching
source available with the binary. For downloads, put clear directions to
the corresponding source beside the download link and keep the sources
available at no extra charge.
