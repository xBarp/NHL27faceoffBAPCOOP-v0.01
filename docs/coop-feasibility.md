# NHL 27 Online Co-op Be A Pro: Phase 0 Feasibility Report

Status: Discovery complete at repository/documentation level; running-game validation is required.

Repository facts:

- Branch: `feat/coop-bap-feasibility`
- Commit: `cbc1550aea40629ec940da9cdceb9691686f4b0d`
- Requested upstream base reported by Git: `nhl27-enhanced`
- Deployment clarification: Faceoff is being used through CrossCrease for this investigation.
- The checkout contains the controller diagnostics change and co-op feasibility notes; `spec.md` remains pre-existing and untracked.
- The main checkout's submodules remain uninitialized. A separate source clone on D: has the pinned submodules initialized.
- CMake, Ninja, LLVM-Mingw, and Visual Studio Build Tools with ClangCL are installed under `D:\Faceoff-test\toolchain`. Visual Studio registered Windows SDK 10.0.26100.0 in the standard Windows Kits location. The D: ClangCL build produced the diagnostic emulator; the installed Faceoff runtime was not changed.

## 1. Repository and build

Verified:

- The project is a 64-bit CMake/C++20 emulator build. The root build configuration is in [CMakeLists.txt](../CMakeLists.txt), requiring Clang or GCC and registering 64-bit-only support.
- The repository documents Windows 10/11, an AVX2 CPU, Visual C++ Redistributable, a Vulkan/graphics setup, and a copy of NHL 27 in [README.md](../README.md).
- PGO build instructions for a clang-cl Windows build are in [tools/pgo/README.md](../tools/pgo/README.md). The documented profile build requires Ninja, `clang-cl`, AVX2, and the clang 19.1.5 or compatible PGO profile.
- Submodules are declared in [.gitmodules](../.gitmodules).

Unknown:

- Whether all submodules and their pinned commits can currently restore in this environment.
- Whether the baseline builds successfully on this machine.

## 2. Be A Pro identification and player-control findings

Verified:

- No NHL 27 Be A Pro-specific create-player, career-player, roster, progression, or save-layout symbols were found in repository source or documentation.
- In the latest isolated two-controller run, the user confirms Player 2 cannot join the same team or any team in the Be A Pro pre-game setup. The emulator log shows user `1001` / host `5` / handle `2` opened and repeatedly polled, but all recorded button states are neutral and there are no `Player2 host=5 button=...` events (Player 1 button events are present). This run therefore did not capture a Player 2 button reaching the emulator and cannot establish how the game responds to a delivered press.
- Read-only inspection of the isolated `eboot.bin` found a SELF header followed by an ELF64 x86-64 image, with readable, uncompressed load segments. Its native strings identify `NHL::GameModes::View::BapCreationTeamSelect`, `NHL::GameModes::Job::BapCreationTeamSelect`, and `NHL::GameModes::Data::BapTeamSelect`. The image also contains the BAP team-select routes `nhl:bap-creation:team-select:info:get:01.00.00`, `nhl-job:bap-creation:team-select:info:get:01.00.00`, and `nhl:bap:team-select:enter:notify:01.00.00`, plus `BeAPro_EnterTeamSelect`/`BeAPro_ExitTeamSelect`.
- The executable contains `DisableTeamSelection`, `TeamSelect_LockUserTeams`, and `is_coop_player` strings. Disassembly of their direct references lands in repeated field/descriptor-registration code, not an observed Be A Pro eligibility branch. These names alone do not prove which flag blocks Player 2; `is_coop_player` is not evidence that the Be A Pro career path consumes that field.
- A raw-string search of the package's TOC and initfs metadata did not find those selector markers. This is not a complete asset search: most game assets reside in Frostbite CAS bundles and were not unpacked.
- [Tessellation.cpp](../src/graphics/shader/recompiler/Tessellation.cpp) contains a Be A Pro crash note, and [textureCache.cpp](../src/graphics/host_gpu/renderer/cache/textureCache.cpp) identifies Be A Pro stills. These are graphics fixes, not player-control APIs.
- [CHANGELOG.md](../CHANGELOG.md) and [nhl27-enhanced.md](nhl27-enhanced.md) document Be A Pro crash, image, and long-session testing. They do not expose Be A Pro internals.

Unknown:

- How Be A Pro creates or identifies its human-controlled player.
- Whether the pre-game restriction is intentional or caused by a missing secondary-user assignment path.
- Whether Be A Pro consumes non-neutral input from handle `2` for team assignment or skater control.
- Which `BapCreationTeamSelect` handler filters local users or assigns users to teams.
- Whether the `TeamSelect_LockUserTeams` or `DisableTeamSelection` fields participate in this particular Be A Pro flow.
- How the game associates the career player with an in-match skater.
- Whether a Be A Pro match can represent more than one human-controlled skater.
- How the game handles stoppages, line changes, penalties, replays, goalie changes, or period transitions.
- Whether separate attributes, statistics, progression, and career histories are represented in game structures.

## 3. Controller and local player infrastructure

Verified:

- [emulatorConfig.h](../src/common/emulatorConfig.h) defines `MAX_PLAYERS = 4` and derived guest user IDs.
- [controller.h](../src/libs/controller.h) documents four virtual player slots and exposes controller/user routing APIs.
- [controller.cpp](../src/libs/controller.cpp) assigns physical SDL gamepads to virtual player slots in connection order, keeps assignments fixed until disconnect, and routes keyboard input to a configurable player.
- `RefreshPlayers`, `PadOpen`, `PadGetHandle`, `PadReadState`, `PadRead`, and `PlayerForHandle` in [controller.cpp](../src/libs/controller.cpp) provide independent player pad handles and independent input histories.
- [libUserService.cpp](../src/libs/libUserService.cpp) exposes the logged-in player list and login/logout events for up to four user slots.
- [multi-controller.md](multi-controller.md) describes local multiplayer support and explicitly warns that virtual devices do not establish compatibility with a particular game's user-selection behavior.

Assessment:

The emulator can present up to four independent pad ports, and the latest run confirms the game opens both local user ports and polls handle `2` with `PadRead` through the Be A Pro career flow and match presentation. All recorded Player 2 button states were neutral, so this is not evidence that NHL 27 consumes non-neutral Player 2 input or maps that port to a second Be A Pro skater. The pre-game UI failure is observed; the game-side reason and user-to-skater mapping remain unknown.

## 4. AI control

Unknown:

- The current NHL 27 source was not found to contain skater-AI ownership or human-control structures.
- No repository code establishes whether AI control remains assigned to all non-human skaters while multiple pad ports are open.

Running-game validation is required before this can be marked as a feasibility fact.

## 5. Existing networking and session functionality

Verified:

- CrossCrease integration is enabled through `CROSSCREASE_ONLINE_CONFIG` in [crosscreaseOnline.cpp](../src/libs/crosscreaseOnline.cpp). It remaps mapped EA/PSN hostnames, supplies the configured local address and online identity, routes supported HTTP/HTTPS traffic through the configured gateway, and can map ports.
- [crosscreaseSocial.cpp](../src/libs/crosscreaseSocial.cpp) and [crosscreaseLive.cpp](../src/libs/crosscreaseLive.cpp) implement CrossCrease friends/social and live-match reporting. These services provide identity and match observation, not shared Be A Pro career authority or authoritative game-state synchronization.
- [network.h](../src/libs/network.h) implements guest socket, DNS, epoll, TCP/UDP, NAT, HTTP, SSL, and NP/network-control APIs.
- [network.cpp](../src/libs/network.cpp) implements host-name mapping and a CrossCrease HTTP gateway. `CROSSCREASE_ONLINE_CONFIG` is loaded fail-closed when configured data is invalid in [crosscreaseOnline.cpp](../src/libs/crosscreaseOnline.cpp).
- The UDPP2P socket path in [network.cpp](../src/libs/network.cpp) uses guest socket type `6`, binds its native socket on UDP `3658`, and recognizes virtual match ports. Guest P2P datagram framing and receive handling are explicitly unsupported; the same file returns `EOPNOTSUPP` for P2P receive.
- [docs/online.md](online.md) says existing match traffic runs peer-to-peer over UDP `3659`, while matchmaking, sign-in, results, friends, and live-rink reporting use the community server.
- [crosscreaseOnline.h](../src/libs/crosscreaseOnline.h) provides host, IP, identity, authorization, and HTTP gateway integration. Its implementation is not a Be A Pro session or match-result authority.

Assessment:

The repository has networking infrastructure and an existing Online Versus transport through CrossCrease, but the source does not show a reusable Be A Pro session model or a synchronized career match protocol. Whether NHL 27's existing match transport can carry a Be A Pro match is unknown. CrossCrease configuration details and credentials must not be copied into the repository or diagnostic logs.

## 6. Save and progression representation

Verified:

- [libSaveData.cpp](../src/libs/libSaveData.cpp) implements PS5 SaveData search, mount, memory, parameter, sync, backup, and unmount operations.
- SaveData directories map beneath `_SaveData/<title-id>/<save-dir>/<user-id>` for guest users. The mount implementation is `/savedata0` through `/savedata15`, from [saveDataMountSlots.h](../src/libs/saveDataMountSlots.h).
- `sce_sdmemory` save memory is stored as `param.bin` and `memory.dat` in [libSaveData.cpp](../src/libs/libSaveData.cpp).
- The save implementation provides host file and mount primitives only. It does not know NHL 27 career-player structures or progression rules.
- [README.md](../README.md) confirms `_SaveData` is shared by emulator builds.

Unknown:

- NHL 27 save directory names and in-file formats.
- Player, team, season, schedule, match statistics, or progression layouts.
- Validation rules and supported save migrations.
- Which host operations game code calls for Be A Pro writes.

No binary offsets or save layouts can be asserted without runtime traces or a debugger.

## 7. Exact source surfaces to inspect or modify

Verified code surfaces:

- Local controller routing: [controller.cpp](../src/libs/controller.cpp), [controller.h](../src/libs/controller.h), [emulatorConfig.cpp](../src/common/emulatorConfig.cpp), and [libUserService.cpp](../src/libs/libUserService.cpp).
- Generic networking: [network.cpp](../src/libs/network.cpp), [network.h](../src/libs/network.h), [libNet.cpp](../src/libs/libNet.cpp), and [crosscreaseOnline.cpp](../src/libs/crosscreaseOnline.cpp).
- Save plumbing: [libSaveData.cpp](../src/libs/libSaveData.cpp) and [saveDataMountSlots.h](../src/libs/saveDataMountSlots.h).
- Online-side integration: [crosscreaseOnline.h](../src/libs/crosscreaseOnline.h) and [docs/online.md](online.md).

No exact NHL 27 Be A Pro symbol or modification point is verifiable in this repository. Any game-specific hooks must be identified through guest API traces or debugger observations before source changes are proposed.

## 8. Feasibility assessment

**Conditional go for discovery, not for implementation.** One isolated test observed that Be A Pro's pre-game setup does not allow Player 2 to be placed on a team, despite both controller ports opening and Player 2 input reaching the emulator. This is a concrete mode-level blocker, not proof that a title-specific patch is feasible.

The repository supports:

- Up to four emulator controller/player ports.
- Independent local controller input and login/logout events.
- Generic save mounting and host-side save storage.
- Existing Online Versus network infrastructure.

The core requirement remains unverified:

- Can NHL 27 run two human-controlled Be A Pro skaters in one match?
- Can the game preserve separate career-player identities through faceoffs, shifts, stoppages, penalties, line changes, and periods?
- Can existing online synchronization support Be A Pro, or is a separate adapter required?

If NHL 27 cannot represent two simultaneous human-controlled skaters, implementation must stop before networking and career work, as required by the specification.

## Phase 1 status

The emulator-side local pad and user-routing implementation is present and covered by automated tests. A same-team Quick Play test succeeded with two controllers. The latest visual Be A Pro selection attempt on the recovered isolated build again did not allow Player 2 to join a team. A subsequent tracing-enabled run confirms handle `2` is opened and polled, but no non-neutral Player 2 input was captured, so the selector's response and in-match assignment remain untested. The run reached match presentation without the earlier indirect-register abort; performance still showed 30 FPS windows and occasional stalls. This does not establish whether the game can support two career skaters or what game-specific patch would be required. No co-op feature is implemented. Follow [docs/coop-phase1.md](coop-phase1.md) for the runtime procedure and remaining evidence.

## Highest-risk blockers

1. No source-level proof that Be A Pro supports two human-controlled skaters.
2. No verified game-to-controller assignment or skater-identity mapping.
3. No known save/progression structure.
4. Existing UDPP2P receive/framing support is explicitly incomplete.
5. Existing online support is documented only for Online Versus, not Be A Pro.
6. CrossCrease provides matchmaking/identity/network substitution, but no verified Be A Pro session or career-result authority.
7. Determinism of the NHL 27 match simulation is unknown.
8. A same-build Be A Pro/Quick Play comparison is still needed to distinguish the pre-game mode restriction from missing pad polling.

## Proposed local two-player proof of concept

1. Initialize the clean baseline and obtain two local gamepads.
2. Set `KYTY_DBG_CONTROLLERS=1` and log player pad opens, user IDs, assignments, and input events.
3. Enter a local Be A Pro match with two logged-in emulator users.
4. Assign each physical pad to the two expected NHL 27 user slots.
5. Test independent movement and actions before playing.
6. Repeat after faceoffs, goals, replays, stoppages, line changes, power plays, period changes, and pause/resume.
7. Verify that all other skaters remain AI-controlled.
8. Confirm the original single-player Be A Pro path remains unchanged.

Success criterion: two distinct NHL 27 skaters accept independent input and retain their assignments across match transitions.

## Next safe implementation step

The controller diagnostics report each player's successful `PadOpen`, `PadGetHandle` requests, and rate-limited `PadReadState`/`PadRead` samples when `KYTY_DBG_CONTROLLERS=1`. The updated emulator is staged as `D:\Faceoff-test\tools\nhl27\builds\dev`; the prior RC18 executable is preserved as `kyty_emulator.exe.rc18-baseline`. The latest retry remained alive through match presentation and confirmed handle `2` reads; the next test must capture a non-neutral Controller 2 press at the pre-game selector, then compare with Quick Play on the same build.

Next:

- Compare Be A Pro and Quick Play with two controllers using the staged read-tracing build.
- Capture whether Be A Pro receives a non-neutral input from handle `2` at its pre-game selector.
- If Be A Pro reads handle `2` but still blocks team assignment, identify the game's Be A Pro control-assignment path before considering any title-specific patch.

Do not alias both pads to Player1, alter save code, or add speculative game offsets. No source-level Be A Pro user-to-skater hook has been identified.

## Running-game or debugger questions

- Does NHL 27 open one or multiple `scePad` handles for Be A Pro?
- Which user ID does each handle use?
- Can Be A Pro log in a secondary user during a career match?
- Does it select a skater from the user ID or from an internal roster/line index?
- Can two career-player roster entries be controlled simultaneously?
- Is AI control transferred or interrupted during each match transition?
- Does a line change select the wrong skater or disconnect player control?
- Is the match simulation deterministic across separate PCs?
- Is existing online match data lockstep, state-replicated, or otherwise structured?
- What SaveData directories, files, and calls does Be A Pro use?
- Which in-memory structures contain the career player ID, skater identity, team, roster, statistics, and progression?
- What is the exact match-end and result-validation flow?

