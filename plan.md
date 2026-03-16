# CS 246 A5 - DD1 Plan
**Cristophe Chen, Hanz Po, Rachel Wei**

This document pairs with `uml.pdf` and explains the classes, their responsibilities, and how the project will be implemented. It also covers changes from the earlier draft (effect stack, expiring blocks, aliasable commands, etc.) and answers the design questions in the handout.

---

## 1. Goals & Scope
- Two-player, turn-based Tetris variant with 11x15 visible boards (+3 reserve rows) and synchronous text+graphics output.
- Support levels 0-4, scripted sequences, random/block probabilities, heavy/star rules, special actions (blind/heavy/force), command multipliers, aliases, macros, and replayable scripts.
- Make it easy to add new levels, commands, effects, and display types later.

---

## 2. High-Level Architecture

See `uml.pdf` for the diagram

| Subsystem | Key Classes | Purpose |
|-----------|-------------|---------|
| Core Session | `BiquadrisApp`, `GameSession`, `TurnManager`, `Player`, `Board`, `ScoreBoard`, `EffectPipeline`, `BlockLifecycleTracker` | CLI entry, command loop, per-player state, scoring, and managing active effects. |
| Blocks & Levels | `Block` hierarchy, `BlockQueue`, `LevelProfile` hierarchy, `SequenceSource`, `ExpiringBlockPolicy` | Block geometry, spawn queue, level-dependent block generation, expiring block logic. |
| Special Actions | `StatusEffect` hierarchy, `SpecialActionType` | Implements blind/heavy/force stackable effects. |
| Command Layer | `CommandProcessor`, `CommandBinding`, `MacroLibrary`, `Command` hierarchy, `CommandSource` hierarchy | Parsing, multipliers, aliases, macros, stdin/script execution. |
| Presentation | `DisplayHub`, `DisplayObserver`, `TextDisplay`, `GraphicsDisplay`, `SessionSnapshot` | Model-to-view bridge for text and graphics observers. |

The `GameSession` owns everything except OS resources. It produces a `SessionSnapshot` after each command and sends it to `DisplayHub`.

---

## 3. Class Responsibilities

### Core Session
- **`BiquadrisApp`** - Parses CLI flags (`-text`, `-seed`, script file overrides, `-startlevel`), sets up RNG, input sources, and launches `GameSession::start()`. Responsible for usage/help output.
- **`GameSession`** - Central controller. Queues parsed `CommandToken`s, delegates to players, applies turn rules, requests renders via `DisplayHub`, and handles restarts. Tracks pending special actions (after >=2 cleared lines).
- **`TurnManager`** - Keeps active/opponent players, flips turns after drops, and records whether a special action is owed.
- **`Player`** - Wraps a `Board`, `ScoreBoard`, `BlockQueue`, `EffectPipeline`, and `BlockLifecycleTracker`. Public API lets commands spawn, move, drop, and apply effects without exposing internals.
- **`Board`** - Owns the 11x18 grid (private), the current falling block geometry, and collision/rotation tests. Provides `translate`, `rotate`, `hardDrop`, `clearFullRows`, and `reset`.
- **`ScoreBoard`** - Encapsulates current score, high score, and the per-level scoring rules (line clear formula + per-block bonus).
- **`EffectPipeline`** - Stores active `StatusEffect`s, calls their hooks on move/drop/turn, and reports blind state to displays. This way, stacking multiple effects doesn't require handling every possible combination.
- **`BlockLifecycleTracker`** - Tracks spawned blocks vs. expiration policies. Signals when blocks of special types (e.g., "expires after 10 other blocks fall") should vanish, satisfying the spec question about disappearing blocks.

### Blocks & Levels
- **`Block` (abstract)** - Provides `type()`, `cells()`, `rotateCW/CCW`, `shift`, and metadata such as `LifecycleTag` (level generated, expiry info). Concrete classes (`IBlock` ... `StarBlock`) define starting layouts.
- **`BlockQueue`** - Holds current/next block per player. Asks its `LevelProfile` for new instances, lets force effects override the next type, and ensures the opponent's next block is visible per rules.
- **`LevelProfile` (abstract)** - Handles block probabilities, heaviness, star-drop counters, and optional scripted sequences. Methods: `nextBlock`, `isHeavy`, `onBlockPlaced`, `enableSequence`, `useRandom`.
- **`SequenceSource`** - Wraps script files with rewind-on-EOF semantics for level 0/norandom modes.
- **`ExpiringBlockPolicy`** - Describes extra rules like "certain blocks disappear after N drops unless cleared." Policies only need to plug into `LevelProfile`.

### Special Actions
- **`StatusEffect`** - Base class with `onApply`, `onMove`, `onDrop`, `isExpired`. Derived classes:
  - `BlindEffect` toggles a blind flag, auto-expires after the next drop.
  - `HeavyEffect` injects vertical motion on horizontal moves; effects stack to make blocks heavier.
  - `ForceEffect` overrides the opponent's next block and triggers immediate loss if spawning fails.
The `EffectPipeline` just iterates effects; no giant `switch` is needed.

### Command Layer
- **`CommandProcessor`** - Parses repeat prefixes, resolves minimal unique prefixes, expands macros, and executes commands. Supports `addAlias` (renaming) and `defineMacro`.
- **`CommandBinding`** - Maps tokens to `Command` objects, ensuring alias changes do not require recompiling each command class.
- **`MacroLibrary`** - Stores user-defined macros (name -> token list) and handles expansion, enabling the macro feature hinted at in the spec.
- **`Command` (abstract)** - `execute(GameSession&, PlayerId, unsigned repeat)` plus metadata (`name`, `matches`). Concrete commands handle moves, rotates, drop, level changes, random/norandom, block override, restart, script execution, rename, macro creation, and special-action selection.
- **`CommandSource`** - Interface for stdin and scripted input files. Enables features like `sequence file` and makes the interpreter testable.

### Presentation
- **`SessionSnapshot`** - A read-only snapshot of the game state: board grids, active/next blocks, scores, effect status, pending prompts.
- **`DisplayHub`** - Notifies registered `DisplayObserver`s after each processed command (including multiplier sequences). Minimizes redraws by batching within one command token.
- **`DisplayObserver`** - Interface for `TextDisplay` and `GraphicsDisplay`. Additional observers (e.g., a debug logger) can subscribe later without touching the model.

---

## 4. Game Flow Overview
1. `BiquadrisApp::run` seeds RNG, loads scripts, instantiates displays, and calls `GameSession::start`.
2. `CommandSource` (stdin or script) provides a line. `CommandProcessor::process` handles repeat prefixes, alias resolution, macro expansion, then dispatches to the matching `Command`.
3. Commands call into `Player` APIs. Movement operations notify `EffectPipeline::onMove`, while `drop` triggers:
   - `Board::hardDrop` + `Board::clearFullRows`.
   - `ScoreBoard` updates (line clear formula `(level + lines)^2` plus per-block bonus).
   - `LevelProfile::onBlockPlaced` (heavy gravity adjustments, star counters, expiring-block tracking).
   - `TurnManager::onDropResult` (set special-action prompt if >=2 lines).
   - Opponent `BlockQueue::refill` so their next block is known immediately.
4. `GameSession` composes a `SessionSnapshot` and passes it to `DisplayHub`, which redraws text and graphics once per command, even when the command had a multiplier.
5. If a special action is owed, `GameSession` prompts the active player. The chosen `SpecialActionType` creates a `StatusEffect` applied to the opponent via `EffectPipeline`.
6. The session continues until EOF, `restart`, or a player loses (cannot spawn block).

---

## 5. Answers to Project Questions

### Q1: How could you design your system (or modify your existing design) to allow for some generated blocks to disappear from the screen if not cleared before 10 more blocks have fallen? Could the generation of such blocks be easily confined to more advanced levels?

**Answer:** We add an `ExpiringBlockPolicy` class that attaches expiration info to certain block types. When a block is spawned, `BlockLifecycleTracker` records it along with any expiration threshold (e.g., "expires after 10 blocks"). Each time a new block is placed, the tracker decrements counters for all tracked blocks. When a block's counter reaches zero and it hasn't been cleared, the tracker tells the `Board` to remove its remaining cells.

This design confines expiring blocks to advanced levels easily: only `Level4Profile` (or higher) would attach an `ExpiringBlockPolicy` to certain block types. Lower levels simply do not attach any policy, so no expiration logic runs. Adding or removing expiring behavior requires no changes to `Board`, `Block`, or command classes.

### Q2: How could you design your program to accommodate the possibility of introducing additional levels into the system, with minimum recompilation?

**Answer:** `LevelProfile` is an abstract class, and each level (0-4) has its own subclass (`Level0Profile`, `Level1Profile`, etc.) that defines block probabilities, heaviness rules, and special mechanics like star blocks.

A `LevelRegistry` factory maps level numbers to profile constructors. To add `Level5Profile`, a developer:
1. Creates the new `Level5Profile` class implementing `LevelProfile`.
2. Registers it in `LevelRegistry::make(5)`.

No changes to `Board`, `Player`, `GameSession`, or any command classes are required. Only the new profile class and the registry entry need to be compiled.

### Q3: How could you design your program to allow for multiple effects to applied simultaneously? What if we invented more kinds of effects? Can you prevent your program from having one `else`-branch for every possible combination?

**Answer:** `EffectPipeline` stores a list of active `StatusEffect` pointers. Instead of using nested if-statements for every combination of effects, we just loop through the list and call each effect's hooks. Each `StatusEffect` subclass (`BlindEffect`, `HeavyEffect`, `ForceEffect`) implements:
- `onApply()` - initialization when effect is added
- `onMove(Direction)` - called after each move command
- `onDrop()` - called when a block is dropped
- `isExpired()` - returns true when effect should be removed

When a move occurs, `EffectPipeline` loops through all active effects and calls `onMove()` on each. Effects stack naturally: two `HeavyEffect`s each add their downward push independently. Adding a new effect just means creating a new subclass - no changes to `EffectPipeline` or other classes.

### Q4: How could you design your system to accommodate the addition of new command names, or changes to existing command names, with minimal changes to source and minimal recompilation? (We acknowledge, of course, that adding a new command probably means adding a new feature, which can mean adding a non-trivial amount of code.) How difficult would it be to adapt your system to support a command whereby a user could rename existing commands (e.g. something like `rename counterclockwise cc`)? How might you support a "macro" language, which would allow you to give a name to a sequence of commands? Keep in mind the effect that all of these features would have on the available shortcuts for existing command names.

**Answer:** Each command is its own class with an `execute()` method:

1. **Command objects:** Each command (`LeftCommand`, `DropCommand`, etc.) is a subclass of `Command`. Commands are instantiated once and stored in `CommandBinding`.

2. **Name resolution:** `CommandBinding` maps string tokens to `Command` objects. The `CommandProcessor` resolves user input (including minimal unique prefixes) by querying this map.

3. **Rename support:** A `rename` command (e.g., `rename counterclockwise cc`) calls `CommandBinding::addAlias("cc", counterclockwiseCommand)`. The old name remains valid unless explicitly removed. This requires no recompilation of other commands.

4. **Macro support:** `MacroLibrary` stores user-defined macros as name -> token-list mappings. During parsing, `CommandProcessor` checks if a token is a macro name and expands it to its token sequence before resolution. Macros can contain other commands or even other macros (with cycle detection).

5. **Prefix handling:** When aliases or macros are added, `CommandProcessor::matches()` dynamically recomputes valid prefixes to ensure uniqueness. For example, adding alias `cc` would affect what prefixes are valid for `clockwise` vs `counterclockwise`.

### Additional Design Decisions

- **Adding future displays:** New displays just register with `DisplayHub`. We don't need to change `GameSession` to add something like a debug output window.
- **Minimal redraws for multiplied commands:** Commands perform their loops internally, but `GameSession` only calls `DisplayHub::publish()` once per command token, meeting the spec's "redraw once per command" rule.

**Note:** Some details (like exactly how `MacroLibrary` handles recursive macros) may change as we implement and test.

---

## 6. Implementation Roadmap

| Part | Dates | Rachel | Hanz | Toph |
|------|-------|--------|------|------|
| 1 | Nov 21 | Finalize UML + design doc | Finalize UML + design doc | Finalize UML + design doc |
| 2 | Nov 22-23 | `Block` hierarchy (all 8 shapes) + rotation/shift logic | `Board` + collision/placement/row-clear tests | `ScoreBoard` + enums (`Direction`, `Rotation`, `BlockType`) |
| 3 | Nov 24 | `SequenceSource` + `ExpiringBlockPolicy` | `LevelProfile` base + `Level0Profile`-`Level4Profile` | `BlockQueue` + `BlockLifecycleTracker` |
| 4 | Nov 25 | `StatusEffect` hierarchy (`BlindEffect`, `HeavyEffect`, `ForceEffect`) | `EffectPipeline` | `Player` (integrates Board, ScoreBoard, BlockQueue, EffectPipeline, BlockLifecycleTracker) |
| 5 | Nov 26 | `TurnManager` | `GameSession` (core loop without commands) | `SessionSnapshot` + `DisplayHub` + `DisplayObserver` interface |
| 6 | Nov 27 | `TextDisplay` | `GraphicsDisplay` | `Command` base + `CommandBinding` + `CommandProcessor` skeleton |
| 7 | Nov 28 | Movement/rotation commands (`left`, `right`, `down`, `clockwise`, `counterclockwise`, `drop`) | Level/block commands (`levelup`, `leveldown`, `random`, `norandom`, `I`, `J`, etc.) | Game control commands (`restart`, `sequence`) + alias/macro support (`rename`, `MacroLibrary`) |
| 8 | Nov 29 | Special action selection flow + integration tests | Scripted scenario testing | Final integration + edge case fixes |
| 9 | Nov 30 | Final checks and submission to Marmoset | Final checks and submission to Marmoset | Final checks and submission to Marmoset |

Each milestone should end with a compiling build so partial functionality can still be submitted if needed. Each group member will use Git to ensure seamless collaboration. `main` should always contain a compiling build.

---

## 7. Checklist (Due Date 1)
- [x] UML diagram (rendered PDF as `uml.pdf`).
- [x] Plan of attack with responsibilities and estimated dates (Section 6).
- [x] Answers to project questions (Section 5).
- [x] This document exported as `plan.pdf`.

---

This design should let us add features without major rewrites.
