# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
This project does not adhere to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## Unreleased

Note: This list is inexhaustive due to poor development practices, oops!

### Added

- ECS.
- Animations - [`511e18d`](https://github.com/5-erin/Phoenix/commit/511e18dc7e8bb5d0bdeb531ba32b96f12a26ddc3).
- General improvements to Debugger.
- `@phoenix/` library alias, which now contains all previously-global libraries (`imgui`, `json`, `fs`, `parallel`, `task`, `system`) - [`9358c0d`](https://github.com/5-erin/Phoenix/commit/9358c0d2a083f6af9841dd2d7d5e7b687e842cc2).
- `@phoenix/engine`, `/history`, `/input`, `/log`, `/profiler`, `/scene`, `/schedule`, `/tools`, `/version`, `/window`.
- `Matrix.scaled` constructor, and `:WithTranslation`, `:WithRotation`, `:WithScale` methods - [`78dc3f4`](https://github.com/5-erin/Phoenix/commit/78dc3f49c0df81e9ab2730aef8279ae2ba461104), [`74987dd`](https://github.com/5-erin/Phoenix/commit/74987ddba2495d46ab0b3f48c0ac49e9ca1b39e6).
- `_RUNTIME` global - [`32b14f7`](https://github.com/5-erin/Phoenix/commit/32b14f73a53673d28a0bd1549a5fe14709f060ad).
- Script editor supports breakpoints that can be hit at runtime and enter into the Debugger - [`7e8011e`](https://github.com/5-erin/Phoenix/commit/7e8011ecbe336c2b3300480b9b0bfc43467ce302).
- `@std/` [runtime standard library](https://lute.luau.org/std/) - [`9358c0d`](https://github.com/5-erin/Phoenix/commit/9358c0d2a083f6af9841dd2d7d5e7b687e842cc2).
- `@home` filesystem alias - [`dc81b0e`](https://github.com/5-erin/Phoenix/commit/dc81b0e5d40ea7d874e5a020afcf83dd0cb427e1).
- Script time-out system - [`2a0bc99`](https://github.com/5-erin/Phoenix/commit/2a0bc9929bda261d12bf1e0cc7881e3233877979).
- Bloom - [`1f52565`](https://github.com/5-erin/Phoenix/commit/1f52565aa2e0613f827d277da05651c5221a1d79).
- Native code generation support for scripts - [`cb8944b`](https://github.com/5-erin/Phoenix/commit/cb8944b30751925f7dbfe6f6644c1a3f779e16a8).
- Editor: Pre-compiling bytecode for game exports - [`182e961`](https://github.com/5-erin/Phoenix/commit/182e96125fdb896810ee3679fed4bd0aba1779e0).
- Editor: Automatic model re-import - [`c32d1cf`](https://github.com/5-erin/Phoenix/commit/c32d1cf7ad1e38053f24ca0c7128e0378c83f990).
- Editor: `Enumerations` page in Documentation viewer - [`e9b8a3c`](https://github.com/5-erin/Phoenix/commit/e9b8a3c549ffb9c1570f1b9d0e747c53a56d7d00).
- Editor: Camera entity visualization - [`fe9b12a`](https://github.com/5-erin/Phoenix/commit/fe9b12acc52baa09e7d8dbc432793849fa81d6b3).
- Editor: Git integration - [`068d4f4`](https://github.com/5-erin/Phoenix/commit/068d4f416baf00fdcc94cb7c764808e3d413a8f1).

### Changed

- Executable, project, and repository name has changed from `PhoenixEngine` to `Phoenix` - [`85ad5d2`](https://github.com/5-erin/Phoenix/commit/85ad5d24446b2565598c78c2d87b0cc33bb05b5b).
- `Matrix` datatype is now immutable - [`f0cca09`](https://github.com/5-erin/Phoenix/commit/f0cca09dccfb6960d280c1ace409bab9c9983ee9).
- Several `imgui.` functions will now take `vector` instead of individual `x` and `y` components.
- Library members have been renamed to be `camelCase` as opposed to `luacase`.
- Renamed `matrix.Position` to `.Translation` - [`74987dd`](https://github.com/5-erin/Phoenix/commit/74987ddba2495d46ab0b3f48c0ac49e9ca1b39e6).
- Change default script entry point to `scripts/main.luau` - [`fa76d0f`](https://github.com/5-erin/Phoenix/commit/fa76d0f).
- Change engine launch arguments to use two hyphens instead of one - [`fa45811`](https://github.com/5-erin/Phoenix/commit/fa4581176d58d6bafee2539544f27dbd35314db2).
- Built-in assets, such as `!White` or `!Cube`, now lie in the virtual `phoenix://` path namespace (such as `phoenix://textures/White` and `phoenix://meshes/Cube` - paths without a file extension may not be read with `fs.read`) - [`fc3ddce`](https://github.com/5-erin/Phoenix/commit/fc3ddcedc623ca185fe4ce25fad72b7fdba2f3f0).

### Removed

- Prior `GameObject` and component system.
- `TreeLink` was removed and has no equivalent - [`78ef02a`](https://github.com/5-erin/Phoenix/commit/78ef02a3ac3087de338d43407bcc52df6d33698d).
- `game.Time` was removed, use `os.clock()` instead.
- Profiler functions in `debug.` library, use the `@phoenix/profiler` module instead.
- `History:TryBeginAction`, `:FinishAction`, `:DiscardAction`, all other action APIs were superseded by the simpler `history.noteChanged`.

### Fixed

- Fix `Matrix.new` argument order, and `Matrix.lookAt` type signature - [`cab064b`](https://github.com/5-erin/Phoenix/commit/cab064b8e2138eaf3e2a9b546297465714953b34).

## Prototype 2026.1-APR - 2026-04-01

This is the initial version. No changes here!
