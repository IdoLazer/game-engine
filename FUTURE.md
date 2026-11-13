# Future Considerations & Deferred Decisions

This file tracks architectural decisions where we deliberately chose a simpler approach now, with a known better path forward. It also captures ideas and improvements that came up during development but aren't worth acting on yet.

**When to add here:** Any time we say "this is fine for now, but later we should..." — write it down.  
**When to review:** Before planning a new feature or phase, scan this list. The right time to address a deferred item is when new work naturally touches the same area.

---

## Architecture

### Static subsystems → Service Locator or World Context

**Current:** Renderer2D, Keyboard, Mouse, and ResourceManager are all static classes with `Initialize()`/`Shutdown()` lifecycles managed by Application.  
**Concern:** Each new subsystem adds another static class. At ~8-10 subsystems, initialization order, shutdown order, and inter-dependencies become hard to reason about.  
**Future:** Consolidate into a service locator or a world/context object. Engines like Godot use singletons with an explicit registry; Unreal uses a `UWorld` that owns subsystems.  
**When:** When the static subsystem count starts causing pain — probably around the time we add audio, physics, or networking.

### Immediate-mode OpenGL → Modern pipeline

**Current:** All rendering uses `glBegin`/`glEnd` (OpenGL 1.1 immediate mode). No vertex buffers, no shaders.  
**Concern:** Immediate mode is slow and won't support 3D, lighting, or post-processing.  
**Future:** Move to a modern OpenGL pipeline (VAO/VBO, shaders, batched rendering). This is a large change — essentially a full renderer rewrite.  
**When:** When we start a 3D project or need real rendering performance. The current approach is fine for 2D learning projects.

### Revisiting the entity model

**Current:** Entities are classes with their own logic. Behaviour several kinds of entity share is a plain component the entity holds as a member and hands out through an interface, and work across many entities is a system the scene owns. ECS is not a goal.  
**Future:** An engine component system, where documents compose behaviour (`GetComponent<T>`, components declared in documents, the engine updating components).  
**When:** After the platformer's vertical slice, if new combinations of parts keep forcing new classes.

### A render system

**Current:** Entities draw themselves, and the platformer's highlight system draws highlights after them.  
**Future:** A render system over render components, with `Renderer2D` as the drawing service under it, which takes in the highlight system's drawing.  
**When:** With sprites and animations.

### Declaring systems in documents

**Current:** A game adds its systems in code, before its entities.  
**Future:** Documents declare them.  
**When:** Not set; it goes with the entity model's revisit.

### Entity childing

**Current:** An entity has no parent, so one that follows another sets its own position in its update.  
**Future:** An entity holds a parent handle and a position relative to its parent, and its world position follows the parent's. It came up twice: for whatever copies a body's position, where the camera isn't a plain offset since it stops at the level's edges, and for the latched falcon, which follows its target in its own update instead. To settle when it's built: where the position relative to the parent lives once components exist; what destroying a parent does to its children, since engines destroy them but a latched falcon has to return; and whether physics moves a parent's children inside its step, so a solid child pushes and carries as part of its parent's move. Seen in Unity's transform parents, Godot's node tree, Unreal's attachment and Source's `SetParent`.  
**When:** When something that follows another entity has to be in place during the physics step, such as a solid others stand on or a trigger riding a mover; when a third entity follows another by a plain offset; or when a target that moves itself in its update leaves its follower a frame behind.

### Entity lifecycle events

**Current:** Entities have `Initialize()`, `Update()`, `Render()`, `OnDestroy()`. There are no events for `OnCreated`, `OnDestroyed`, `OnEnabled`, etc.  
**Concern:** Some systems may want to react to entity lifecycle changes (e.g., a spatial index updating when an entity moves).  
**Future:** Add lifecycle events using the existing `Event<void()>` system.  
**When:** When something actually needs to observe entity lifecycle changes. Not worth adding speculatively.

### Game-local `State`/`StateMachine` → `Engine::StateMachine`

**Current:** `State<TStateId>` and `StateMachine<TStateId, TState>` in `games/Platformer/src/StateMachine/` are generic and vocabulary-free, but still game-local. `Player` and `Falcon` both run on them.
**Concern:** Being game-local, it's untested — `tests/` covers engine modules only — so playing the game is the only thing exercising it. Promoting it makes it public API for Snake and Chess too.
**Future:** Move the two headers to `engine/src/Patterns/State/`, wrap them in `namespace Engine`, and add them to `Engine.h`. Drop `GetActiveChain` if it still has no callers by then. Add a `tests/StateMachineTest.cpp` covering shared-ancestor transition ordering (parent stays entered between siblings), reentrant `TransitionTo` from within `Enter()`, and input bubbling.
**When:** Ready whenever — two use cases have held the shape. The open question is only whether to wait for a third, non-Platformer one.

### An entity's primitives are still reachable from any of its states

**Current:** The states are nested classes of the entity they drive — `Player`'s movement states can touch velocity, config coefficients and the wall jump history; `Falcon`'s behavior states can touch the aim point, latch point and command queue. `FalconState`, the shared base, isn't nested and reaches the same primitives through an explicit `friend`.
**Concern:** Nesting is what keeps each entity's API narrow (nothing had to become public for the states to work), but it also means a state _could_ reach for something it has no business touching. Discipline, not the compiler, is what keeps `GlidingState` out of the jump buffer.
**Future:** If it ever bites, give the states a narrow body interface holding just the primitives (`PlayerBody`, `FalconBody`), and pass that to the state base instead of `Player &`/`Falcon &`. That would also retire the `friend`.
**When:** Only if a state actually reaches somewhere it shouldn't. Not worth the indirection speculatively.

### Pre-initialization hook (e.g. `Awake()` or `OnCreated()`)

**Current:** `Initialize()` is deferred — it runs during `FlushPending()` on the first `Update()` frame, not immediately after `Instantiate()`. There is no hook that runs right after an entity is created and its properties are set.  
**Concern:** Code that needs to set up an entity before the first frame (e.g., positioning the player at a spawn point from the world grid) must rely on initialization order between entities within `FlushPending()`. This works today because entities initialize in instantiation order, but it's implicit and fragile.  
**Future:** Add an earlier lifecycle hook (similar to Unity's `Awake()`) that runs immediately after `Instantiate()` + property assignment, before the first frame. `Initialize()` would then only contain logic that's safe to depend on all other entities being awake.  
**When:** When the implicit initialization order causes bugs or when cross-entity setup becomes too complex to reason about.

### Input reaches entities only as events

**Current:** `PlatformerInputManager` publishes events: presses and releases, and the cursor's screen position when the mouse moves. `Player` and `Falcon` keep one-slot command queues to remember that a button is still down - a glide or an aim asked for too early, a jump released during its minimum arc - and a level load drops a held glide or aim, because the new entities never saw the press.
**Concern:** Every mechanic driven by a held button adds another queue and another place that has to clear it. A gamepad cannot be added this way at all: GLFW reports a gamepad's sticks and buttons only when polled, and nothing the game owns updates before the scene's entities.
**Future:** Let the input manager also expose current state (move direction; jump, glide and aim held) for a state to read when it becomes able to act, and give it an update that runs before the scene's, where it can poll a gamepad. Whether a held button should act without a fresh press is a feel decision per input, not only a refactor, and so is whether a stick moves the cursor or aims the falcon along its direction.
**When:** When a new held-input mechanic needs another queue, the dropped input at a level transition is noticed in play, or controller support begins.

### A scene and the application share one lifecycle

**Current:** `Application::ReloadScene` runs `Shutdown`, clears the scene and runs `Initialize`, so a game's `Initialize` and `Shutdown` bracket one scene, not the run. What has to outlive a scene is built in the game's constructor, as the Platformer does with its input manager, before the engine's subsystems exist.
**Concern:** Something that outlives a scene but needs the window, the renderer or a resource has nowhere to be created.
**Future:** Run `Initialize` and `Shutdown` once, and add hooks the engine calls around every scene build. Snake and Chess would move their scene setup into the new hook.
**When:** When a game needs such an object.

---

## Collision

### Non-tile static colliders

**Current:** `PlatformerWorld`'s collision broad phase (`SweepSolid`/`RaycastSolid`/`OverlapsSolid`) only enumerates candidate `Rect`s derived from the tile grid.  
**Concern:** A hand-placed `Rect` that isn't cell-aligned or cell-sized (e.g. a narrow platform or a switch) has no way to participate in Player/Falcon collision sweeps today.  
**Future:** Extend `PlatformerWorld` (or a small sibling holding `std::vector<Rect>`) with manually-placed static colliders, and extend the candidate-gathering step in `SweepSolid`/`RaycastSolid`/`OverlapsSolid` to test both sources. The narrow-phase math (`Rect`, `SweepRectVsRect`) already supports this with zero changes - only broad-phase candidate-gathering needs extending.  
**When:** When the first non-tile collider entity is actually designed.

### Falcon flight collision

**Current:** Neither flight collides per-frame. `Falcon::ReturnToPlayer` flies straight back to the player with no check at all. `MoveToGoal` (outbound) flies straight to `m_gridLatchPoint`, a point validated once by `SetGoal`'s aim-time raycast - not re-checked while flying, so it can't stop partway on incidental geometry a per-frame sweep would catch.  
**Concern:** Inconsistent with how solid the rest of the world behaves - nothing stops the falcon mid-flight in either direction, only the outbound aim itself is validated.  
**Future:** If flying through walls (return trip) or through geometry that appeared after aiming (outbound) actually causes a problem, give both flights a per-frame check - once there's a clear answer for what it should do when blocked (stop and wait, slide along the obstacle, something else).  
**When:** When flying through walls on retrieval, or through changed geometry mid-flight outbound, actually causes a problem in practice, or when we want a consistently physical world.

---

## Falcon Gameplay Systems

Four traversal mechanics tied to the Falcon's state, designed together so each one expresses "what does the falcon's body do from this angle" rather than an arbitrary elemental effect per direction. None of these are implemented yet - logged here before starting so the reasoning behind their shape isn't lost.

### Shoulder glide

**Concept:** While the falcon rests on the player's shoulder (`FalconStateId::OnShoulder`), the player can hold onto its legs mid-air and glide instead of free-falling after a jump.  
**Why:** The most literal reading of "boy has a magical falcon companion" - carrying it turns a fall into flight.

### Stoop dash

**Concept:** While gliding, the player can aim the falcon (the same aim used for latching) and trigger a fast dash towards the aim point, ending the glide.  
**Why:** Riffs on the peregrine falcon's stoop - the fastest dive in nature - giving the glide state a second, more aggressive option instead of only ever being a slow-fall.

### Perch platform

**Concept:** When the falcon is latched into a wall (`m_latchDirection` horizontal), its body becomes a small horizontal platform the player can stand on.  
**Why:** A perched falcon is literally a perch - furniture, not magic.

### Rope swing

**Concept:** When the falcon is latched into a ceiling (`m_latchDirection` pointing up), the player can grab on below it and swing like a pendulum to cross gaps.  
**Why:** A falcon hanging from a ceiling reads naturally as something to swing from.

### Updraft dash

**Concept:** When the falcon is latched into the floor (`m_latchDirection` pointing down), it flaps its wings to give a nearby player an upward dash of momentum - an area effect near the falcon rather than a stand-on-it platform, so it's usable off a run-up instead of requiring a precise landing on its body.  
**Why:** Reframed from an earlier "magic air vortex" idea into a physical wing-flap, so all four latch states stay in the same "physical consequence of the falcon's pose" register instead of one of them being an arbitrary elemental effect.

**Open questions for implementation:** exact glide/dash speed and duration tuning; how the updraft's trigger area is detected (radius check? a `Rect` near the falcon?); whether Perch/Rope/Updraft need real collision registration in `PlatformerWorld` (see "Non-tile static colliders" above) or can be handled bespoke in `Player`/`Falcon` since they're tied to a single entity rather than level geometry.

---

## Levels

### Level entities cannot reach anything that outlives the level

**Current:** A level load destroys every entity and builds the next level's. `Platformer` itself persists, but entities only see the `Scene`, so nothing they can reach survives the load.
**Concern:** An objective that changes the world - a sluice opened in one level, a conversation that differs on the way back - needs state that outlives the level it happened in, and that a death does not undo.
**Future:** A small game-state object owned by `Platformer`, handed to the entities that need it when a level is wired.
**When:** When the first objective has to be remembered across a level load.

### An exit's target is checked only when the player reaches it

**Current:** A `LevelExit` names its target level and spawn point as text, and nothing reads them until the player enters the exit. A level path that does not load throws out of `Initialize` and ends the game; a spawn name the target lacks is reported and the player appears at the target's first `SpawnPoint`.
**Concern:** A typo in an exit is found only by playing to it, and a wrong path costs a restart.
**Future:** Check every exit's target when its level loads, and report it alongside the anchor problems.
**When:** When there are more exits than are walked through in a normal playtest.

### A spawn point's shape decides what an arrival keeps

**Current:** Arriving through an exit, the player appears in the cell of the `SpawnPoint` nearest the cell it left from, so a tall region keeps the row and a wide one keeps the column.
**Concern:** A region that is neither - a box, or a strip entered from an unexpected side - gives an arrival nobody chose.
**Future:** Vertical and horizontal variants of exits and spawn points that say which coordinate carries over.
**When:** When a level needs an entrance the shape rule gets wrong.

### The grid indexes a region by one cell

**Current:** A `LevelRegion` is a `GridEntity`, and `Grid` registers a grid entity at the single cell under its position. A region covering many cells is listed only at its middle one, so `PlatformerWorld` keeps its own lists of spawn points and exits.
**Concern:** `Grid::GetEntitiesAt` would miss a region everywhere but its middle cell.
**Future:** Register a grid entity in every cell it covers, and let the world ask the grid instead of keeping lists.
**When:** When something needs to ask which regions are at a cell.

### Camera follow is rigid

**Current:** `LevelCamera` centers the view on the player every frame and stops at the level's edges.
**Concern:** With no dead zone, smoothing or look-ahead, the whole view moves with every step and jump in a level larger than the screen.
**Future:** A dead zone around the player, smoothing, or look-ahead in the direction of travel, inside `LevelCamera`.
**When:** When a level larger than the screen is played and the motion is uncomfortable.

### A level's sky is a hand-sized quad

**Current:** Each level document carries a `[Tile]` with `WorldSize = 30, 20` as its sky, because the engine's clear color is fixed. It is in world units, so it covers a level of up to 60 by 40 cells.
**Concern:** A level's size now comes from its picture, but its backdrop does not.
**Future:** Let `PlatformerWorld` draw a backdrop sized from its own bounds, or replace the flat sky when art arrives.
**When:** When a level outgrows the quad, or art replaces the flat color.

---

## Build System

### `GLOB_RECURSE` for sources

**Current:** CMake uses `file(GLOB_RECURSE ...)` to collect source files automatically.  
**Concern:** CMake documentation recommends against globbing because new files aren't detected until you re-run CMake. We mitigate this by using `--fresh` in our configure tasks.  
**Future:** If this causes missed-file bugs, switch to explicit source lists or use a file-watcher wrapper.  
**When:** If someone adds a file and the build silently ignores it.

### Per-game compile definitions reach only one engine source

**Current:** `Engine` is an `OBJECT` library compiled once and linked into every game, so a game's compile definitions never reach it. `ResourceManager.cpp` needs one (`GAME_SOURCE_DIR`), so CMake leaves it out of the library and compiles it into each game instead.  
**Concern:** It is a special case in the build - one engine file compiled once per target - and every further per-game value adds another file to that list.  
**Future:** Hand per-game settings to the engine at runtime instead: a project file beside the executable, or a command-line argument like Quake's `-basedir`. No engine source would then depend on which game it is built for.  
**When:** When a second engine source needs a per-game value.

---

## Resource System

### No formal pre-caching

**Current:** `ResourceManager::Load<T>()` loads on first access and caches. There's no way to pre-load resources before they're needed (e.g., during a loading screen).  
**Future:** Add a `Preload()` or batch-load API that populates the cache upfront.  
**When:** When load hitches become noticeable (unlikely for small 2D games, more relevant with large textures or audio).

### Refresh is manual - no file watching

**Current:** `ResourceManager::Load<T>(path, CacheMode::Refresh)` re-reads a resource only when a caller explicitly asks. Nothing notices that a file on disk changed.
**Concern:** Every iteration loop has to route through something that knows to pass `Refresh`. Editing an asset while the game runs does nothing until that code path happens to run again.
**Future:** Watch the asset directory (`ReadDirectoryChangesW` on Windows, or poll `last_write_time`) and refresh the affected resources automatically. The `Reload()` contract already preserves object identity, so nothing holding a resource pointer needs to know it happened.
**When:** When manually triggering a refresh becomes the annoying part of iterating on art or level data.

### Asset paths are relative to the executable

**Current:** `ResourceManager` resolves asset paths against an explicit asset root - the executable's directory, or the game's source directory in Debug. Assets are loose files copied next to the exe.
**Concern:** Loose files mean a shipped game's assets are readable and editable, and every load is a separate file open. There is also no way to load an asset from anywhere but the one root.
**Future:** A virtual file system: mount several roots (a pack file, a patch directory, the loose source tree) and resolve through them in order. `ResourceManager`'s asset root is the single seam this would replace.
**When:** When we ship a build to someone else, or need to override assets without replacing them.

---

## Text Rendering

### Grid font → BMFont (proportional text)

**Current:** `BitmapFont` uses a fixed-width grid atlas — each character occupies the same cell size. Monospace only.  
**Concern:** Monospace looks fine for labels and scores, but proportional fonts look better for UI text, dialogue, or menus.  
**Future:** Support the BMFont `.fnt` format — a text file describing per-glyph metrics (position, offset, advance, kerning). Tools like BMFont and Hiero generate these from any TTF. The rendering loop is nearly identical; it just reads per-character advance/offset from the descriptor instead of assuming fixed width.  
**When:** When a game needs proportional text or multiple font sizes.

### BMFont → Runtime TTF / SDF

**Current (future):** BMFont atlas baked offline at a fixed size.  
**Concern:** Scaling a bitmap font causes blurriness. Multiple sizes require multiple atlases.  
**Future:** Use runtime TTF rasterization (stb_truetype or FreeType) to generate atlases at any size, or SDF/MSDF rendering for resolution-independent text (requires fragment shaders).  
**When:** When we have a modern shader pipeline and need crisp text at arbitrary sizes (likely the 3D project).

### Screen-space text draws through the world camera

**Current:** A `TextEntity` with `ScreenSpace` set converts `ScreenPosition` to a world position when it renders, and ignores the world position every `Entity` has. `Renderer2D` draws it through the one camera, in world units.  
**Concern:** `CharHeight` scales with the camera's world height, and HUD draw order is still instantiation order.  
**Future:** A HUD pass that draws screen-space elements after the world, with its own projection and no world position, like Unity's Screen Space Overlay canvas or Godot's `CanvasLayer`.  
**When:** When a second HUD element appears, or text has to ignore camera zoom.

---

## Serialization

### Documents can name each other, but the engine doesn't resolve it

**Current:** `SceneData` reads a flat list of entities whose properties are value types. `LevelSet::Levels` is a list of paths to other documents, but the engine sees plain strings - when the game instantiates the `LevelSet` it loads the current level's document itself, then carries on with the rest of the root document.
**Concern:** A document is not the whole truth about a scene. The three pointer properties across the games (`Grid*`, `Weapon*`, `const GridCoordinateSystem*`) have no text form either, so `Platformer::Initialize` still wires `SetWorld`, `SetFalcon` and `SetCursor` by hand.
**Future:** A property type the engine recognizes as a reference: load the named document, instantiate it, and hand back the entity. That needs a two-pass load (every entity has to exist before references resolve), a rule for load order, and cycle detection. It would also let Player and Falcon live in their own documents.
**When:** When hand-wiring in `Initialize` becomes the thing standing between a new entity type and a playable level.

### Data sections in documents

**Current:** Every section of a scene document is an entity.  
**Future:** A section read through the type registry like an entity's properties but never instantiated, such as a settings section for the window size, read into `GameContext` (the engine service that will keep what outlives a level).  
**When:** Once something needs one.

### Draw order is instantiation order

**Current:** `Scene` renders entities in the order they were instantiated, so the order of a document's sections decides what draws on top. The Platformer's root document lists `LevelSet` first so that the level it pulls in lands behind Player, Falcon and Cursor. Update order is the same order, and the root document relies on that too: the camera after the player, the cursor after the camera, the falcon after the cursor.
**Concern:** Position in a file is an implicit way of saying "behind". Reordering sections for readability changes what covers what, and an entity spawned mid-game can only ever land on top.
**Future:** An explicit layer (or order) property on `Entity` that `Scene::Render` sorts by, so depth is stated in the document rather than implied by it.
**When:** When something spawned at runtime has to draw behind an existing entity, or a document's reading order and its draw order need to differ.

### No saving back to a scene document

**Current:** Documents are read-only. `PropertyParser<T>` turns text into a value; nothing turns a value back into text, and `TileLegend` only maps characters to tiles.
**Concern:** An in-game editor needs to write what it changed. Without saving, edits have to be typed into the file by hand.
**Future:** A matching `PropertyWriter<T>` (or a `ToString` beside each `Parse`), plus the reverse of `TileLegend`, and a document writer that keeps comments where it can. `FileSystem::WriteTextFile` is already there.
**When:** When we build an in-game editor, which is the only thing that needs it.

### Snake and Chess still hold their data in C++

**Current:** `CHESS_PIECES_DATA`, `TURN_LABEL_DATA` and `GAME_OVER_LABEL_DATA` are `EntityInfo` tables in `ChessConstants.h`; Snake does the same. Only the Platformer reads scene documents.
**Concern:** Two ways to describe the same thing. The Chess board's 32 pieces are exactly the repetitive data a document handles better than a C++ table.
**Future:** Move them to scene documents. Chess needs a `PropertyParser` for its `PieceColor` and `Type` enums; the rest is float, Vec2, Color and string, which are built in.
**When:** When either game is touched for another reason. Nothing is wrong with them today.

---

## Physics

Physics is the platformer's for now, built on the `ido/platformer` branch until it moves to the engine.

### Exclusions on each collider over the layer table

**Current:** A collider has a layer, and one table says which layers meet, the same for every collider.  
**Future:** Exclusions on each collider over that table, as Unity's `excludeLayers` and Unreal's per-component responses.  
**When:** When a collider needs an exception its layer can't give it.

### A simulated body

**Current:** Bodies are kinematic: a body's kind decides how it moves.  
**Future:** A kind whose step comes from forces, picked by a new value of the enum a body's `Kind` property takes. It needs a fixed timestep, a solver or a library such as Box2D, and rules for how it meets actor and solid bodies; with a library, every collider also needs a copy in the library's world.  
**When:** When a game needs a body moved by forces. A swinging rope doesn't; it's a constraint in a player state.

### The actor kind's maximum speed

**Current:** The actor kind has no maximum speed: a body with no movement code keeps a platform's speed in the air until it hits something, and slides along the floor forever after landing.  
**Future:** A maximum speed for the actor kind.  
**When:** Once a crate exists.
