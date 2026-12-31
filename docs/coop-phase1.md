# NHL 27 Phase 1: Local Dual-Control Proof

Status: Emulator-side infrastructure is implemented and covered by tests. Quick Play confirms same-team two-controller play. In the latest isolated Be A Pro attempt, the pre-game setup did not allow Player 2 to be placed on a team.

## Phase 1 runtime observation

The initial Be A Pro recording showed no visible second-player assignment. In an earlier isolated D: `dev` run, the user confirmed that Be A Pro's pre-game setup would not allow Player 2 to be placed on a team. Quick Play still confirms same-team two-controller play. That diagnostic log shows both guest users opened (1000/handle 1 and 1001/handle 2) and records 12 Player 2 button transitions. This rules out a missing host connection in that run, but does not establish whether Be A Pro reads handle 2 or why its team-selection flow excludes Player 2.

The follow-up read-tracing attempt on December 30 exited during Be A Pro with `unsupported indirect SH register offset 0x3e2` (`SH_NUM` is `0x300`). The emulator's indirect-register handler aborted before the assignment test could finish. Quick Play frame windows immediately before the crash were about 30 FPS. The final Player 2 sample was neutral, so this run does not establish whether Be A Pro accepted or polled Player 2. The log is preserved at `D:\Faceoff-test\tools\nhl27\play_log_bap_test_crash_20261230.txt`.

To keep the isolated test from immediately aborting on a potentially stale or damaged indirect register table, the handler now routes out-of-range entries through its existing bounded table re-read/recovery path. This is diagnostic recovery, not support for register `0x3e2` and not a Be A Pro co-op implementation. The Release emulator was rebuilt, `failed_files` passed, and the staged dev binary was updated; the prior staged binary is preserved as `kyty_emulator.exe.before-sh-register-recovery`. A Be A Pro retry is still required.

The recovery-build retry reached the Be A Pro career screen and remained alive through at least 179 seconds. The user again reported that the pre-game selector would not add Player 2. No `0x3e2` abort was present in that run's log, but it recorded an 11.7-second frame at t=99 before recovering to about 30 FPS. This launcher run did not enable controller read tracing, so it does not show whether Be A Pro polled Player 2. The isolated `dev` config now enables `KYTY_DBG_CONTROLLERS=1` for the next run; the original config is preserved as `cfgGlobal.json.before-controller-debug`.

The recording `Base Profile 2026.12.30 - 17.54.57.03.DVR.mp4` was an uninstrumented observation; it did not establish whether Windows/SDL detected Controller 2 or whether NHL 27 opened its pad.

The matching Faceoff run log, `Documents/CrossCrease/Faceoff/play_log_previous.txt` (last written at 17:55), narrows this down:

- The emulator assigned both devices: Player1 is user `1000` / host `6`; Player2 is user `1001` / host `5`.
- Player2 button events are present, so Controller 2 input reaches the emulator's Player2 slot.
- The log has an `opened Player1` line but no `opened Player2` line. This is inconclusive: the old trace checked for handle `1` for every player, so it failed to report Player2's valid handle `2`.

The follow-up log at that stage showed Be A Pro opened both pad ports and Player 2 button transitions reached the emulator. The previous RC18 executable is preserved beside the isolated D: `dev` build as `kyty_emulator.exe.rc18-baseline`. This is diagnostic infrastructure only; Be A Pro is not enabled for co-op yet. The subsequently collected December 30 trace is described below and did not record Player 2 button transitions.

The existing trace did not show whether NHL 27 polls handle 2 through `PadReadState` or `PadRead`. Opt-in read tracing is now built and staged; compare Be A Pro with Quick Play to determine whether Be A Pro consumes Player 2 input after opening the port.

In the December 30 tracing-enabled retry, the log confirms Player 2 connected as user `1001` / host `5`, opened handle `2`, and was repeatedly polled by `PadRead` through the Be A Pro career flow and match presentation. Every recorded button state remained neutral (`0x00000000`); the log contains no `Player2 host=5 button=...` event, while it does record Player 1 button events. The user confirms that at the Be A Pro pre-game selector Player 2 cannot join the same team or any team. This confirms the visual selector failure, but this particular trace did not capture a Player 2 button reaching the emulator, so it cannot establish that Be A Pro rejected an input it actually received or map input to a second skater. Earlier Quick Play testing did capture Player 2 transitions; that was a separate run.

Read-only inspection of the isolated `eboot.bin` found a SELF-wrapped ELF64 x86-64 image with readable native strings. It identifies the dedicated `NHL::GameModes::View::BapCreationTeamSelect`, `NHL::GameModes::Job::BapCreationTeamSelect`, and BAP team-select request routes. References to `DisableTeamSelection`, `TeamSelect_LockUserTeams`, and `is_coop_player` disassemble as field/descriptor registration code, not a verified Be A Pro input-eligibility branch. No game-file bytes were changed.

The same diagnostic run recorded 3.85-second and 3.06-second waits while the associated GPU work took only about 2-33 ms. System commit was near its limit at about 46.8 of 48.9 GB. This performance issue is separate from the Be A Pro team-assignment failure.

## Purpose

Phase 1 determines whether NHL 27 can assign two human-controlled career skaters to two local emulator pad ports while keeping every remaining skater under AI control.

This is a local proof of concept. CrossCrease should remain outside this test unless the runtime trace needs to verify that the emulator's online configuration does not alter local pad routing.

## Existing emulator-side coverage

Verified automated coverage already exists:

- `TestTwoPlayerInputIsolation` in [ControllerSettingsTests.cpp](../tests/ControllerSettingsTests.cpp) verifies independent button and axis state for two pads and isolation from keyboard/unowned-device input.
- `ControllerSdlIntegrationTests.cpp` verifies real SDL virtual gamepad events, guest pad handles, UserService login lists, reconnect behavior, and cross-player input isolation.
- `TestPerPlayerReadHistory`, `TestPerPlayerPadPorts`, and `TestPerPlayerOutputIsolation` verify independent histories, ports, and output routing.
- `CMakeLists.txt` registers `controller_settings_tests`, `user_service_multi_user_tests`, and `controller_sdl_integration_tests`.

These tests prove emulator pad routing. They do not prove NHL 27 can use two human-controlled skaters.

## Runtime setup

1. Use the isolated D: `dev` runtime with NHL 27 `01.003.001`; it does not replace the installed Faceoff runtime.
2. Connect two physical controllers before starting Faceoff.
3. Start the fallback emulator with controller diagnostics enabled:

```powershell
D:\Faceoff-test\tools\nhl27\play-nhl27.ps1 -GamePath 'D:\NHL 27\PPSA34063-app0' -ControllerDebug
```

4. Use Faceoff or the emulator's normal local Be A Pro launch path.
5. Keep CrossCrease disabled for the initial proof unless an online-enabled build is specifically required.
6. Before the match, retain `play_log.txt` and the emulator output window.

## Importing backed-up saves into the isolated test

The test launcher runs the emulator with `D:\Faceoff-test\tools\nhl27` as its working directory, so save data is read from `D:\Faceoff-test\tools\nhl27\_SaveData`. NHL 27's primary-user saves for title ID `PPSA34063` are under `_SaveData\PPSA34063\<save-directory>`. The desktop backup's `BeAPro*` slots and `Profile0` have been copied there; the original backup remains untouched. This does not guarantee NHL 27 will accept the save format, so confirm the profile and career appear in-game before making any test changes.

## Runtime test sequence

1. Start Be A Pro and create or load a career that places two selectable skaters on the same team.
2. Login or assign Player1 and Player2 through NHL 27.
3. Open NHL 27's Be A Pro or local control screen.
4. Press a unique button on Player1's pad and confirm only the intended Player1 pad handle changes.
5. Repeat with Player2.
6. Move the left stick on each pad independently and confirm no cross-control.
7. Enter a match and identify the two controlled skaters clearly in the HUD.
8. Hold or move each pad and confirm one skater responds exclusively to each pad.
9. Confirm opponents and all unassigned teammates continue to use AI.

Repeat the test after:

- Faceoff and puck drop
- Goal and replay
- Period change
- Pause and resume
- Line change/substitution
- Stoppage
- Penalty and power play
- Goalie change
- Injury or ejection if reachable
- Player disconnect/reconnect

## Diagnostic observations

With `KYTY_DBG_CONTROLLERS=1`, the emulator log should show:

- Player1/Player2 slot assignment
- Host controller ID and guest pad handle
- Guest user ID
- Guest `PadReadState`/`PadRead` handle and sampled button state
- Login/logout events
- Button input owner

Record observations for each step, including:

- The two guest user IDs
- The two pad handles
- The skater name/position controlled by each handle
- Whether control is lost, transferred, or duplicated
- The exact transition where any failure occurs

Do not record online IDs, tokens, passwords, or CrossCrease configuration secrets.

## Acceptance criteria

Phase 1 passes only if all of these are observed in NHL 27:

- Two distinct skaters can be assigned to two pad ports.
- Player1 input controls only Career Player1.
- Player2 input controls only Career Player2.
- AI continues to control every other skater.
- Control assignments survive the tested match transitions.
- Player disconnect behavior is explicit and does not corrupt the match.
- The original single-player Be A Pro path remains unchanged.

If NHL 27 cannot represent two simultaneous human-controlled skaters, stop and report the blocker. Do not proceed to networking or career implementation.

## Automated checks

When a build toolchain is available, run the smallest relevant targets:

```powershell
cmake -S . -B _Build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build _Build/windows --target controller_settings_tests user_service_multi_user_tests controller_sdl_integration_tests
ctest --test-dir _Build/windows --output-on-failure -R "controller_settings|user_service_multi_user|controller_sdl_integration"
```

The build commands are validation targets only. They cannot establish that NHL 27 maps two guest pad ports to two career skaters.
