NHL 27 Online Co-op Be A Pro
Technical Specification and Development Brief
Status: Initial proposal --- discovery required before
implementation
Target: Existing NHL 27 PC recompilation/modding ecosystem (PuckPeak
/ Faceoff)
Primary outcome: Two players on separate PCs share one persistent Be
A Pro career and independently control their own skaters during games.
1. Project summary
Develop an optional multiplayer modification that extends the existing
NHL 27 PC recompilation project to support online co-op Be A Pro.

Two players connect from separate Windows PCs and participate in the
same career:
- Each player owns and controls a distinct created Be A Pro character.
- Both characters belong to the same team and shared career.
- Both players can control their own skaters during the same match.
- The game controls all other skaters through its existing AI.
- Each player has separate statistics, attributes, progression, and
  career history.
- The team shares its roster, schedule, results, standings, and season
  progression.
- Career data persists between sessions and can be recovered after a
  disconnect.
This document describes the desired product and a proposed engineering
approach. It does not assume that the game engine already supports
multiple human-controlled career players or that Faceoff's existing
online systems can be reused unchanged. Those are discovery questions.
2. Goals
2.1 Player experience
1. A player can create a co-op career or join an invitation.
2. Two players can create or select separate career players.
3. Both players are assigned to the same team in the same career.
4. Both players can independently control their own skater during a
   match.
5. Non-player-controlled skaters remain under game AI control.
6. Each player receives individual match statistics and progression.
7. Both players see the same team results, standings, schedule, and
   season state.
8. Either player can leave and later rejoin without losing the shared
   career.
9. The career can advance only once for each completed match.
2.2 Technical goals
- Extend the existing recompilation project rather than create a
  separate game.
- Reuse existing Faceoff/PuckPeak infrastructure where source
  inspection confirms it is suitable.
- Keep the modification modular and optional.
- Preserve compatibility with unmodified single-player Be A Pro and
  existing supported modes.
- Keep persistent career state separate from transient match
  networking state.
- Make all changes testable and diagnosable.
3. Non-goals for the first release
The initial version does not need to support:
- More than two human players.
- Players on opposing teams.
- Cross-platform play.
- Public matchmaking.
- Cross-career trades between different co-op groups.
- Full online franchise or league administration.
- New gameplay animations or major presentation changes.
- Replacing the game's existing AI, physics, or simulation systems.
- Supporting every possible Be A Pro event before the core match loop
  works.
The first milestone is a controlled two-player proof of concept, not a
complete career mode.
4. Key assumptions and discovery requirements
Before implementation, inspect the actual checked-out source code and
document what is true.

Do not assume any of the following:
- That the recompilation exposes all required game functions.
- That Be A Pro can store or reference two human-controlled players.
- That the existing online mode supports career matches.
- That the existing network protocol is deterministic or suitable for
  Be A Pro.
- That a save file can safely be edited by an external tool.
- That a particular source path, function name, structure, offset, or
  memory address exists.
Required discovery report
The developer must identify, with real source references where
available:
1. Repository, branch, commit, build instructions, compiler, and
   dependencies.
2. Existing networking implementation, transport, session model, and
   synchronization strategy.
3. Existing online game flow from session creation through match
   completion.
4. Be A Pro initialization and career-player creation flow.
5. How the game selects the human-controlled skater.
6. How controller devices and inputs are mapped to players.
7. How substitutions, line changes, stoppages, penalties, and
   intermissions affect player control.
8. Where player identity, team assignment, statistics, and progression
   are represented.
9. How career saves are loaded, written, and validated.
10. Which required hooks are available in the recompilation and which
    are not.
11. Whether the game simulation is deterministic enough for lockstep, or
    whether another synchronization model is needed.
12. Known constraints, risks, and a recommended minimal proof of
    concept.
Every claim about the code must cite an actual file, symbol, or
reproducible observation. If something cannot be located, report it as
unknown rather than inventing it.
5. Proposed high-level architecture
The following is a target architecture, not a claim about the current
implementation.
5.1 Game client
Each participant runs their own supported PC game/recompilation build.

Responsibilities:
- Rendering, audio, UI, and local input.
- Local gameplay simulation as required by the selected networking
  model.
- Sending the local human player's input or state.
- Receiving the other player's input or authoritative state.
- Displaying shared career information.
- Reporting completed match results to the career service through a
  trusted host/server flow.
The game client must not be trusted to unilaterally award career
progression or overwrite another player's profile.
5.2 Match session layer
A match-session component coordinates the two game clients.

Responsibilities:
- Create and join a private two-player session.
- Associate each authenticated participant with one career-player
  identity.
- Exchange input or simulation data.
- Coordinate match start, pause, stoppages, period transitions, and
  match end.
- Detect disconnects, timeouts, incompatible builds, and protocol
  mismatches.
- Support clean session termination and reconnect where technically
  feasible.
The discovery phase must determine whether to extend the existing
Faceoff networking system or implement a separate protocol adapter.
5.3 Career service
A small service is responsible for persistent shared career state.

Responsibilities:
- Create and load a co-op career.
- Invite and authorize the second participant.
- Maintain membership and player ownership.
- Store both player profiles and their development.
- Store the shared team and season state.
- Accept validated match results exactly once.
- Apply progression and update standings atomically.
- Provide backups, recovery, and versioned migrations.
The career service should be logically separate from real-time match
synchronization. A match should not require database writes on every
frame.
5.4 Persistent data model
A relational database such as PostgreSQL is a reasonable candidate if a
server is required. A local prototype may use SQLite. The final choice
should follow the existing project's deployment constraints.

Suggested logical entities:
  Entity                              Purpose
  Career                            Shared career ID, season, team,
rules, version

  CareerMember                      Participant identity, role, join
status

  CareerPlayer                      Created player identity and
game-specific player data

  PlayerProgression                 Attributes, XP, development,
progression history

  TeamState                         Team identity, roster references,
record

  ScheduleGame                      Fixture, date, opponent, status

  MatchSession                      Session ID, participants,
build/protocol versions

  MatchResult                       Final score, player statistics,
result status

  AppliedResult                     Idempotency key preventing
duplicate progression
CareerEvent                       Awards, injuries, contracts,
milestones, and other events
Store game-specific player data using documented or reverse-engineered
structures only after their layout and validity rules are established.
Avoid blindly writing unknown binary offsets.
5.5 Identity and ownership
Each career player must have a stable career-specific ID.

The service must enforce:
- One participant owns each human-controlled player.
- A participant cannot control the other participant's player.
- A career has no more than two members in the first release.
- Rejoining a career restores the same player identity.
- A player cannot join two active match sessions for the same career
  simultaneously.
6. Gameplay requirements
6.1 Two independently controlled skaters
This is the highest-risk requirement.

The game currently may assume one human-controlled skater in Be A Pro.
The implementation must first establish whether its player-control
system can represent two simultaneous human-controlled skaters.

Required behavior:
- Player A's input controls only Career Player A.
- Player B's input controls only Career Player B.
- The AI does not take control of either assigned human player.
- The AI continues to control all other skaters.
- A player's identity remains associated with the correct skater after
  stoppages and game-state transitions.
- Control does not silently transfer to the other player's skater.
- Disconnect behavior is explicit and does not corrupt the match.
Investigate all relevant transitions, including:
- Faceoffs and puck drops.
- Goals and replays.
- Penalties and power plays.
- Line changes and substitutions.
- Period breaks and overtime.
- Injuries and ejections.
- Goalie changes.
- Pause and resume.
- Match completion.
If the engine cannot represent two human-controlled players without a
substantial rewrite, stop and report the blocker before proceeding.
6.2 Position and line behavior
The first prototype may use two fixed positions to simplify testing, for
example centre and right wing.

The full design should support:
- Different positions for each participant.
- Separate line assignments.
- Independent player attributes and roles.
- Correct control after line changes.
- A clear policy for a participant's player being benched, injured, or
  temporarily unavailable.
Do not assume both players must always be on the ice simultaneously. The
desired final behavior is that each player controls their own career
character whenever that character is active. If the game cannot support
this, document the limitation and propose a transparent fallback.
6.3 AI behavior
The AI must retain control of every non-human skater. The modification
must not disable team AI globally.

Test:
- Teammate positioning and support.
- Opponent AI.
- Goalies.
- Line changes.
- Special teams.
- Loose-puck behavior.
- Recovery after either human player disconnects.
7. Networking requirements
The networking design must be chosen after inspecting the existing
implementation.

Possible approaches include:
Option A: Deterministic lockstep
Both clients simulate the same game and exchange timestamped inputs.

Advantages: - Potentially less state bandwidth. - Both clients can use
the existing simulation.

Risks: - Any simulation divergence can cause desynchronization. -
Requires deterministic behavior across both PCs. - Input delay or
rollback may be necessary. - The game may not be deterministic enough
for this approach.
Option B: Authoritative simulation or state synchronization
One peer or a dedicated host is authoritative for relevant gameplay
state, and the other client receives synchronized state.

Advantages: - Can tolerate non-deterministic simulation more easily. -
Provides a clearer authority model.

Risks: - May require deeper game hooks. - State replication and
reconciliation can be difficult. - Peer hosting can introduce fairness
and reliability concerns.

Do not choose lockstep simply because an existing mode uses it. First
test the Be A Pro simulation and identify the data that must be
synchronized.
7.1 Session protocol
At minimum, the protocol should define:
- Protocol version.
- Game/recompilation build identifier.
- Career ID.
- Match/session ID.
- Participant ID.
- Career-player ID.
- Input or state sequence number.
- Simulation tick or timestamp.
- Match phase.
- Disconnect and reconnect state.
- Match result identifier.
Reject incompatible builds and malformed messages safely.
7.2 Network reliability
The implementation should handle:
- Packet loss.
- Packet reordering.
- Latency spikes.
- Temporary disconnects.
- Reconnect attempts.
- Duplicate match-result submissions.
- Session timeouts.
- Host shutdown.
Do not store passwords, authentication tokens, or private credentials in
plaintext logs.
8. Shared career and progression requirements
8.1 Career creation
One participant creates a career and invites another. The second
participant joins and creates or selects their own career player.

Both players must agree on:
- Team.
- Career rules and difficulty.
- Period length and gameplay settings.
- Roster and game-build compatibility.
- Starting career state.
8.2 Match completion
After a match:
1. Confirm both clients have reached a consistent match-end state.
2. Establish one canonical result.
3. Validate the result and player statistics.
4. Assign a unique result ID.
5. Apply each player's statistics and progression.
6. Update the shared team record and standings.
7. Mark the result as committed.
8. Return the updated career state to both clients.
The operation must be atomic or recoverable. A retry must not award XP
twice or apply the team result twice.
8.3 Individual progression
Each player has independent:
- Overall rating.
- Attributes.
- XP or equivalent development currency.
- Player role/build.
- Match statistics.
- Career milestones.
- Awards and history.
Progression rules should initially reuse the game's existing Be A Pro
logic wherever possible. Avoid implementing a second progression system
until the original rules are understood.
8.4 Shared season state
The career shares:
- Team identity and roster state.
- Schedule and results.
- Team record.
- League standings.
- Playoff qualification and bracket.
- Season transitions.
- Championship history.
Both players must see the same season state after reconnecting.
8.5 Events and decisions
Some career events may assume only one protagonist. Investigate
interviews, agent interactions, coach feedback, contracts, trades,
injuries, and other career events.

For the first release, define a simple policy:
- Individual events belong to the relevant player.
- Team-wide decisions are shared or controlled by an agreed career
  owner.
- No event may silently overwrite the other player's player data.
- Any unsupported event must fail safely or use a documented fallback.
9. Save system and recovery
The career service should maintain a canonical shared career record.

Requirements:
- Versioned save schema.
- Automatic backups at safe checkpoints.
- Atomic updates after completed matches.
- Recovery after a client crash.
- Recovery after a server restart.
- Reconnect to the same career and player identity.
- Detection of stale or conflicting client-side save data.
- Clear error messages for incompatible save versions.
Do not allow two clients to independently overwrite the full career
save. Use server-side versioning or optimistic concurrency checks.
10. Security and integrity
Even for private friend-only sessions:
- Authenticate participants.
- Authorize access to a specific career.
- Validate that a participant owns the player they claim to control.
- Validate match-result IDs and reject duplicates.
- Validate input sizes and message formats.
- Rate-limit session creation and invitation endpoints.
- Avoid executing code or loading arbitrary files received from peers.
- Keep credentials out of source control and logs.
- Do not distribute copyrighted game executables, assets, or game
  dumps.
The first release may be private/invite-only. Public matchmaking is
outside the initial scope.
11. Development phases and acceptance criteria
Phase 0 --- Repository and feasibility audit
Work - Record repository and commit. - Build the unmodified
project. - Map existing Be A Pro hooks. - Map player-control and
controller-input logic. - Map existing networking. - Map career saves
and progression. - Identify engine limitations.

Acceptance - Reproducible baseline build. - Technical report with
real source references. - No speculative function names or offsets. - A
clear go/no-go recommendation for dual-player control.
Phase 1 --- Local dual-control proof of concept
Work - Determine whether two separate skaters can be assigned to two
controllers. - Add the smallest possible experimental control hook. -
Preserve AI control for all other skaters. - Test stoppages and line
changes.

Acceptance - Two different skaters can be independently controlled
in one match. - Inputs do not cross-control the players. - AI continues
to control everyone else. - The original single-player mode still works.

If local dual control is impossible, stop and document why before
attempting online work.
Phase 2 --- Online match proof of concept
Work - Reuse or extend the existing network/session layer where
appropriate. - Connect two separate PCs. - Synchronize the two players'
control. - Add session compatibility checks. - Test disconnects and
match transitions.

Acceptance - Two PCs can complete a match with separate
human-controlled skaters. - Both clients remain sufficiently
synchronized. - Disconnect behavior is safe and documented. - No career
progression is required yet.
Phase 3 --- Shared career identity
Work - Add co-op career creation and invitation. - Assign two stable
career-player IDs. - Persist team and player membership. - Rejoin an
existing career.

Acceptance - Both participants load the same career. - Each
participant controls only their own career player. - Reconnecting
restores the correct player identity.
Phase 4 --- Results and progression
Work - Collect and validate match results. - Apply individual
statistics and progression. - Update team results and standings. - Add
idempotent result processing.

Acceptance - Both players receive correct individual statistics. -
Team record and standings update once. - Repeated submissions do not
duplicate rewards. - Reconnecting shows consistent progression.
Phase 5 --- Season completion
Work - Support schedule progression. - Support playoffs and season
transitions. - Integrate supported Be A Pro events. - Add backups,
migrations, and recovery.

Acceptance - A shared career can progress across multiple games and
seasons. - Both players see the same team and season state. - Recovery
works after disconnects and server restarts.
Phase 6 --- Private beta and release
Work - Test with different PCs and network conditions. - Document
installation and setup. - Document supported game/recompilation
versions. - Provide logs and troubleshooting guidance. - Package only
original mod code and required configuration.

Acceptance - Clean installation on two separate PCs. - Repeatable
private co-op session. - No known career-save corruption issues. - Clear
compatibility and known-issues documentation.
12. Testing plan
At minimum, test:
  Test                                Expected result
  Both players join the same career   Both load the same team and season

  Players control separate skaters    Inputs remain independent

  One player scores                   Correct player's statistics update

  Both players score in one match     Both records update correctly

  Goal replay and faceoff             Control assignments persist

  Line change                         Correct career-player control is
restored

  One player disconnects              No career corruption

  Player reconnects                   Same player and career are restored

  Match result is submitted twice     Progression is applied once

  One client crashes after match      Result can be recovered safely

  Server restarts                     Career data remains intact

  Single-player Be A Pro is launched  Existing behavior remains intact
Incompatible client build joins     Join is rejected with a useful
error
13. Observability and debugging
Add structured logs for:
- Career creation and loading.
- Participant join/leave.
- Player-to-controller assignments.
- Match/session creation.
- Match phase changes.
- Network sequence and synchronization errors.
- Disconnect and reconnect events.
- Match-result validation.
- Progression application.
- Save version and recovery operations.
Logs should include career/session IDs and player IDs, but never secrets
or authentication tokens.

Provide a diagnostic bundle that users can share without exposing
credentials.
14. Suggested repository organization
Do not create these paths blindly. First inspect the repository's
existing conventions and propose where each responsibility belongs.

Potential logical modules:
coop/
  session/
  networking/
  player_control/
  career/
  persistence/
  progression/
  results/
  diagnostics/
  tests/
docs/
  coop-feasibility.md
  coop-architecture.md
  coop-protocol.md
  coop-testing.md
Keep the implementation modular. Avoid mixing career database code into
low-level per-frame gameplay hooks.
15. Development rules for the coding agent
1. Inspect the repository before editing.
2. Record the current commit and build a clean baseline.
3. Read the project's contribution, build, and coding instructions.
4. Do not invent function names, offsets, structures, or APIs.
5. Cite the exact source locations supporting technical claims.
6. Separate verified facts from hypotheses.
7. Prefer small, reviewable changes.
8. Make changes on a dedicated feature branch.
9. Do not overwrite the user's working installation or saves.
10. Add tests or reproducible test procedures for each milestone.
11. Build after each meaningful change.
12. Report build errors honestly; do not claim success without a
    successful build.
13. Do not start the next phase until the current phase's acceptance
    criteria are met.
14. If a technical blocker requires a major redesign, stop and present
    options before proceeding.
15. Do not download, distribute, or commit copyrighted game files,
    proprietary assets, or user game dumps.
16. First task to assign to Claude Code
We are investigating an online co-op Be A Pro modification for NHL 27
PC using this existing recompilation repository.

Read the repository instructions and inspect the source code. Do not
modify any files yet.

Produce a feasibility report for the project described in this
specification.

Specifically investigate:
1. How Be A Pro creates and identifies its human-controlled player.
2. How the game assigns controller input to a skater.
3. Whether the game can represent two independently human-controlled
   skaters in the same match.
4. How AI control is assigned to the remaining skaters.
5. How substitutions, line changes, stoppages, and period transitions
   affect control.
6. What multiplayer networking and session functionality already
   exists in this repository.
7. Whether the existing networking model can support Be A Pro
   gameplay.
8. How Be A Pro saves, player statistics, and progression are
   represented.
9. Which exact files and symbols would need modification.
For every finding, provide exact source paths and symbol names when
available. Distinguish verified findings from hypotheses. Do not
invent APIs, offsets, or capabilities.

Finish with: - A feasibility assessment. - The highest-risk technical
blockers. - A proposed local two-player proof of concept. - The
smallest first implementation task. - A list of questions that require
a running game or debugger to answer.

Do not implement anything until the report is reviewed.

17. Definition of success
The project is successful when two people on separate PCs can:
1. Join the same persistent Be A Pro career.
2. Each control their own created player in the same match.
3. Play alongside AI-controlled teammates.
4. Complete games and receive separate individual statistics and
   progression.
5. Share team results, standings, schedules, and playoffs.
6. Disconnect and reconnect without losing the career or corrupting
   either player.
The first critical milestone is not the database, menus, or
progression. It is proving that two independently controlled Be A Pro
players can exist in one match. All later work depends on that
capability.