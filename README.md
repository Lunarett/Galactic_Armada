# Galactic Armada

An Unreal Engine C++ space-combat prototype. Pilot a fighter through a defended station and destroy its four energy cores.

## Setup Guide (Windows)

1. Install Unreal Engine 5.8.4.
2. In the project folder, run `BuildProjectFromSource.bat` and wait for `BUILD COMPLETED SUCCESSFULLY`.
3. Double-click `GalacticArmada.uproject` to open Galactic Armada in Unreal Editor.

All C++ files are in `Source/`. Assets and other binary data are in `Content/`.

## Controls

| Key | Action |
| --- | --- |
| W / S | Throttle |
| Left / Right Arrow | Roll |
| Up / Down Arrow | Pitch |
| A / D | Yaw |
| Space | Shoot |
| Left Ctrl | Boost |

## Start here

The main design choice is to separate **what an actor can do** from **who decides what it should do**. A controller chooses actions; the pawn provides them. A ship variant can tune its movement and abilities without tying those settings to player input or future AI behavior. The turret uses the same split: its controller makes decisions, its pawn carries them out, and animation presents the result.

The quickest C++ reads are [HealthComponent](Source/GalacticArmada/Private/Components/HealthComponent.cpp), for reusable gameplay rules, and [ShipBoostAbility](Source/GalacticArmada/Private/Player/Abilities/ShipBoostAbility.cpp), for a stateful feature with explicit cleanup.

## Class guide

| Class | Responsibility |
| --- | --- |
| `AShipPawn` | Shared body for ship variants. Owns the mesh, ability system and gameplay components, and exposes controls to the possessing controller. Handles the ship's collision and death response. |
| `AShipPlayerController` | Binds Enhanced Input, forwards flight/boost commands to the possessed ship, and exposes the player's team to Unreal's team system. |
| `UShipMovementComponent` | Converts flight commands into movement and rotation. Owns speed limits, acceleration, and the movement response to boost. |
| `UShipBoostAbility` | Starts and stops boost. Applies energy drain, observes depletion, and cleans up the effect, listener, tag and movement state when the ability ends. |
| `UBoostAttributeSet` | Stores boost energy and capacity and clamps energy to its valid range. Gameplay Effects configure drain and regeneration. |
| `AShipPlayerCameraManager` | Updates the player's camera effects separately from flight and ability logic. The demo uses an FOV change for boost. |
| `AShipPlayerState` | Holds player team and kill/death counters separately from the possessed ship. |
| `AAITurretController` | Owns turret decisions: who is hostile, what to track, and when to act. |
| `ATurretPawn` | Owns the turret's components and executes the controller's commands. It does not choose targets. |
| `UTurretAnimInstance` | Reads the pawn's rotation state and exposes it to the Animation Blueprint. |
| `UHealthComponent` | Shares damage filtering, health bounds and death notification across actors. Consumers decide what death means for their own behavior or the match. |
| `UCannonComponent` | Reusable gameplay component for configurable groups and timed actions, independent of input and AI decisions. |
| `AProjectileBase` | Represents an in-game projectile and handles its movement, overlap-based hit processing, and lifetime. |
| `AEnergyCore` | Represents a destructible objective and notifies the game mode when destroyed. It does not decide the match result. |
| `ABaseMatchGameMode` | Provides common match setup, team-aware spawn selection and start flow. |
| `ADestroyEnergyCoresGameMode` | Tracks the remaining cores, listens for the player's death, and presents victory or defeat. |
| `ATeamPlayerStart` | Tags placed spawn points with team information for match setup. |
| `UGalacticGameInstance` | Project-specific Game Instance type and Blueprint extension point; currently has no native behavior. |

`GalacticArmada.Build.cs` declares module dependencies. The two `Target.cs` files define the game and editor build targets.

## Screenshots

![A fighter flies alongside the space station, its engines glowing](screenshots/station-flyby.png)

![A fighter approaches the station with a ringed planet in the background](screenshots/station-approach.png)

![The Galactic Armada main menu, with Play and Exit Game options](screenshots/main-menu.png)
