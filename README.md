<div align="center">

<img src="https://raw.githubusercontent.com/JoaoDavi-201000/lossantos-nx/v1.0.0/Los_Santos_NX.png" alt="Los Santos NX" width="240" />

# Los Santos NX

### Grand Theft Auto V · Nintendo Switch · Unofficial Port

![Version](https://img.shields.io/badge/version-2.0.0-238636?style=for-the-badge)
![Platform](https://img.shields.io/badge/platform-Nintendo_Switch-E60012?style=for-the-badge)
![License](https://img.shields.io/badge/license-GPL--3.0-343A46?style=for-the-badge)

**Maintained by JJ (João)**

*An independent homebrew project adapting the Xbox 360 version of Grand Theft Auto V for the original Nintendo Switch.*

[Features](#whats-new-in-200) · [Mods](#world-modifiers) · [Profiles](#graphics-profiles) · [Source & build](#building-from-source) · [Credits](#credits)

</div>

---

## What's new in 2.0.0

Los Santos NX 2.0.0 expands the experience beyond the original port. Graphics settings, cheats, achievements and world modifiers are integrated into the game's pause menu, alongside controls designed for Nintendo Switch.

| Feature | What's included |
| --- | --- |
| Graphics | 20 configurable settings, including handheld and TV resolution, image filters, dynamic resolution, anti-aliasing and frame limit |
| Controls | Normal/inverted layouts, gyro aiming, sensitivity and separate axis inversion |
| Cheats | 35 options, including a selector with 75 character models and five money amounts |
| Achievements | 32 story-mode achievements with progress and filters |
| Mods | 14 selectable world modifiers developed for Los Santos NX |
| Startup | Three official profiles, 12 languages and an optional remembered selection |
| Frame generation | Optional local setup, with Performance and Quality modes |
| Monitoring | Toggle the FPS display using **+ and −** together |

## World modifiers

| **World & environment** | **Gameplay & abilities** |
| --- | --- |
| Permanent Winter | Superhuman |
| Lunar Gravity | Bodyguard |
| Blackout | Telekinesis |
| Meteor Shower | Possession |
| Civil War | Bounty |
| Tsunami | Corrupt Police |
| Vehicle Rain | Explosive Vehicles |

Choose a modifier from the pause menu and restart the port to apply it. One modifier can be active per session. Modifiers are designed for free roam and are suspended during missions and story scenes.

See the [complete Portuguese guide](santosnx.md#mods) for descriptions and controls.

## Graphics profiles

| Profile | Handheld internal resolution | TV reference | Base FPS limit |
| --- | ---: | ---: | ---: |
| Performance | 448 × 252 | 504p | 30 |
| Balanced | 896 × 504 | 648p | 30 |
| Quality | 1152 × 648 | 720p | 25 |

Balanced is the recommended starting point. Actual frame rate varies with the scene, clocks, graphics settings, active mods and hardware conditions. Displayed FPS with optional frame generation is separate from the base simulation rate. The documented observations are not controlled benchmarks or guaranteed performance.

- [Graphics profiles and configuration](docs/PERFIS.md)
- [Complete feature and usage guide (Português)](santosnx.md)

## Building from source

> [!IMPORTANT]
> This is a source-only repository, not a ready-to-play game download. The original game, proprietary updates and assets, compiled NRO, game-derived shader resources and private frame-generation inputs are not included. Use your own lawfully obtained copy of GTA V for Xbox 360 with the compatible TU27 update. Optional frame generation requires your own copy of Lossless Scaling.

The build guide covers Linux/WSL2, devkitPro, dependencies, private inputs and generating the Switch build.

- [Build guide (Português)](docs/COMPILACAO.md)
- [Public source integrity check](tools/check_public.py) and [SHA-256 inventory](SHA256SUMS)
- [Historical release 1.0.0 (EXT1)](https://github.com/JoaoDavi-201000/lossantos-nx/releases/tag/v1.0.0)

## Credits

**JJ (João)** — project maintainer, Switch adaptations and development of the 14 world modifiers.

Based on [LoLrD/gtav-nx](https://github.com/LoLrD/gtav-nx), [gtav-recomp](https://github.com/andrewnakas/gtav-recomp), ReXGlue and other open-source contributions. See the [third-party notices](THIRD_PARTY_NOTICES.md), [adaptation record](licencas/NOTICE-NX.txt) and [license](LICENSE) for attribution and applicable terms.

Grand Theft Auto V and its original assets belong to Rockstar Games and their respective rights holders. Los Santos NX is an independent, unofficial homebrew project and is not affiliated with or endorsed by Rockstar Games, Take-Two Interactive or Nintendo.
