# Third-party notices

| Project | Used for | License |
|---|---|---|
| [gtav-recomp](https://github.com/andrewnakas/gtav-recomp) by Andrew Nakas | `gtav/` (game hooks, manifest, the native renderer in `gtav/src/native/`), `tools/release/`, `tools/game_dll/`, `tools/scripttools/` | GPL-3.0 |
| [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) v0.10.0 by Tom Clay, with portions from [Xenia](https://xenia.jp) | `sdk/` | BSD-3-Clause (`sdk/LICENSE`) |
| [masseffect-nx](https://github.com/nebadasSwifty/masseffect-nx) by NebadasSwifty | the Switch fork of the SDK in `sdk/` (see `sdk/UPSTREAM.md`), `tools/console-test/` | GPL-3.0; SDK changes under the SDK's BSD-3-Clause |
| [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) by ChanseyIsTheBest | the decoded XMA frame cache in `sdk/src/audio/xma_context.cpp`, from its `sdk/` | BSD-3-Clause |
| plume's deko3d back end from [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) (banjo-nx) by ChanseyIsTheBest | `thirdparty/plume/plume_deko3d*`, `thirdparty/plume/uam_api.h` | MIT, as plume |
| The deko3d GLSL converter from [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) by ChanseyIsTheBest | `tools/switch/deko3d_glsl.py` | GPL-3.0 |
| The control flow structurizer of the XenosRecomp in [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) by ChanseyIsTheBest | if/else and do-while emission in `thirdparty/XenosRecomp/XenosRecomp/shader_recompiler.cpp` | GPL-3.0 |
| [deko3d](https://github.com/devkitPro/deko3d) by fincs (devkitPro) | linked into the NRO | zlib |
| Horizon (Switch) layer of the SDK by [StevensND](https://github.com/StevensND) | `sdk/src/**/*_switch.*`, `sdk/src/ui/switch_*.cpp`, `sdk/cmake/rexglue_switch.cmake` | BSD-3-Clause |
| Scripts by [StevensND](https://github.com/StevensND) | `tools/fetch_thirdparty.py` | GPL-3.0 |
| [plume](https://github.com/renderbag/plume) | `thirdparty/plume/` | MIT |
| [XenosRecomp](https://github.com/hedge-dev/XenosRecomp) by hedge-dev | `thirdparty/XenosRecomp/` | MIT |
| [UnleashedRecomp-NX](https://github.com/ChanseyIsTheBest/UnleashedRecomp-NX) | shader translator optimizations in `thirdparty/XenosRecomp/` (constants from uniform buffers, plain moves, texture sizes from constants, colour channel masks, blend skip) | GPL-3.0 |

Everything outside `sdk/` and `thirdparty/` is GPL-3.0 (`LICENSE`).

## lossantos-nx 2.0.0

**Authorship of the 14 mods.** JJ (João) developed the gameplay mechanics and implementation of the 14 selectable modifiers for Los Santos NX. They use native GTA V functions and the port’s infrastructure. The project distributes its modifier code under the [GNU GPL v3](LICENSE). The original game and third-party components remain the work of their respective rights holders. This credit covers the project’s own contributions.

Maintainer of this version: JJ (João). The source baseline is [LoLrD/gtav-nx](https://github.com/LoLrD/gtav-nx) at c880e6c4e96a62483e21527d8aedc68fa3537179. Local work includes startup profiles and languages, input, native pause panels, modifiers, rendering, diagnostics, scheduling and Switch build integration. Later adaptations and credits are listed in [NOTICE-NX](licencas/NOTICE-NX.txt). See [GPL](LICENSE), [LICENSE-NX](licencas/LICENSE-NX.txt), [LICENSE-FG](licencas/LICENSE-FG.txt) and the component notices in the source tree.

The LSFG runtime is a subset of lsfg-deko3d. See [integration notes](gtav/src/native/fg/README-celosia.md). The external preparer is obtained separately from blacklight_reswitch. Neither the game nor the proprietary frame generation resources are part of the source tree.

## Distribution notes for lossantos-nx 2.0.0

The upstream table above records project lineage, including paths from the original tree. Some tools from that tree are absent from this source archive. The GPL statement above describes the project as a whole. File-specific licenses and third-party notices continue to apply to the respective portions.

| Component | Source and terms |
| --- | --- |
| FFmpeg codec sources included in the SDK | [fft_template.c](sdk/thirdparty/FFmpeg/libavcodec/fft_template.c), [mdct_template.c](sdk/thirdparty/FFmpeg/libavcodec/mdct_template.c) and [wmaprodec.c](sdk/thirdparty/FFmpeg/libavcodec/wmaprodec.c) retain their copyright headers and are licensed under [LGPL-2.1-or-later](licencas/COPYING.LGPLv2.1). See the [FFmpeg license information](https://ffmpeg.org/legal.html). |
| ReXGlue and Xenia | [BSD-3-Clause](sdk/LICENSE) covers the corresponding SDK portions, including the layouts and helpers identified in [gtav_pch.h](gtav/fs/gtav_pch.h). See [SDK provenance](sdk/UPSTREAM.md) and the embedded freedreno notice in [ucode.h](sdk/include/rex/graphics/format/ucode.h). |
| MAKO Fast | Eugenio Segala and LoLrD/gtav-nx. [Local filter](gtav/src/native/filters11/mako.frag), GPL-3.0-or-later. |
| lsfg-deko3d | PalindromicBreadLoaf, via Cemu-nx and gtav-nx. The runtime sources identify [GPL-3.0-or-later](gtav/src/native/fg/LICENSE). This grant does not extend to the separate proprietary DLL or its generated resources. |
| XenosRecomp dependencies | [fmt](thirdparty/XenosRecomp/thirdparty/fmt/LICENSE), [smol-v](thirdparty/XenosRecomp/thirdparty/smol-v/license.txt), [xxHash](thirdparty/XenosRecomp/thirdparty/xxHash/LICENSE) and [Zstandard](thirdparty/XenosRecomp/thirdparty/zstd/LICENSE). See also the notices in their tool and test directories. |
| Plume dependencies | [D3D12MemoryAllocator](thirdparty/plume/contrib/D3D12MemoryAllocator/LICENSE.txt), [Vulkan-Headers](thirdparty/plume/contrib/Vulkan-Headers/LICENSE.md), [VulkanMemoryAllocator](thirdparty/plume/contrib/VulkanMemoryAllocator/LICENSE.txt), [metal-cpp](thirdparty/plume/contrib/metal-cpp/LICENSE.txt) and [volk](thirdparty/plume/contrib/volk/LICENSE.md). |

This 2.0.0 source export was assembled in December 2026. See [the adaptation record](licencas/NOTICE-NX.txt) for the upstream revisions and local changes. Dependencies fetched during setup carry their own license files. Keep those notices when redistributing any such dependencies.
