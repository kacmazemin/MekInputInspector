# Mek Input Inspector

An Unreal Engine plugin for inspecting and injecting Enhanced Input actions at runtime. Built on [SlateIM](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/SlateIM).

![MekInputInspector](Resources/example.png)

## Features

### Actions Window
A draggable SlateIM window that displays every active `UInputAction` grouped by `UInputMappingContext`, with live values updated each frame.

- View current action values (boolean on/off, axis 1D/2D/3D)
- Inject input values without a physical device — press buttons, hold/repeat booleans, drag axis sliders
- Mapping contexts are auto-discovered from `UEnhancedPlayerInput` and refreshed on a configurable interval
- Sorted by mapping context priority

### Gamepad Overlay
A viewport-anchored widget that mirrors a gamepad layout (D-pad, face buttons, shoulders, triggers, analog sticks).

- Visual button state (pressed/injecting indicators)
- Stick injection with X/Y sliders and invert-Y toggle
- Per-stick sensitivity settings
- Anchored to the right side of the game viewport

### Editor Integration
When running in the editor, a toolbar dropdown appears next to the Play button with quick-access entries for both tools.

## Console Commands

| Command | Description |
|---------|-------------|
| `MekInspector.ShowActions` | Toggle the Actions inspector window |
| `MekInspector.ShowGamepad` | Toggle the Gamepad overlay widget |

## Settings

Configurable in **Project Settings > Plugins > Mek Input Inspector**, or in `DefaultGame.ini` under `[/Script/MekInputInspector.UMekInputInspectorSettings]`.

| Setting | Default | Description |
|---------|---------|-------------|
| RepeatPeriod | 0.5s | Interval for boolean action repeat-pulse injection |
| bShowTableHeader | true | Show column headers in the actions table |
| bInvertLeftStickY | false | Invert Y axis on left stick injection |
| bInvertRightStickY | false | Invert Y axis on right stick injection |
| LeftStickSensitivity | 5.0 | Left stick drag sensitivity |
| RightStickSensitivity | 1.0 | Right stick drag sensitivity |

## Requirements

- Unreal Engine 5.x
- [SlateIM](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/SlateIM) plugin
- Enhanced Input plugin (included with UE5)

## Installation

1. Clone or copy this repository into your project's `Plugins/` folder
2. Ensure the SlateIM plugin is also installed
3. Enable `MekInputInspector` in your `.uproject` file or via the Plugin Manager
4. Rebuild the project

## Usage

1. Enter Play-In-Editor (PIE) or launch a standalone game
2. Open the console (`~`) and run `MekInspector.ShowActions` or `MekInspector.ShowGamepad`
3. Alternatively, use the toolbar dropdown next to the Play button in the editor

## Architecture

```
MekInputInspector
├── MekInputInspectorModule     # Module startup, console command registration, editor toolbar
├── MekInputInspectorSettings   # UDeveloperSettings for project-wide configuration
├── MekInputActionInfo          # Core data types (FMekInputInjectionState, FMekMappingContextState)
├── MekInputWindow_Actions      # SlateIM window — actions table with injection controls
├── MekInputWidget_Gamepad      # SlateIM viewport widget — visual gamepad overlay
└── MekPrivateAccessor          # Template friend exploit for reading private UE members
```

## Notes

- Automatically stripped from Shipping builds via `WITH_MEK_INPUTINSPECTOR=0`
- Gamepad widgets are cleaned up automatically when worlds are torn down or local players are removed
- The private accessor reads `UEnhancedPlayerInput::AppliedInputContexts` (UE < 5.6) or `AppliedInputContextData` (UE >= 5.6) — this is necessary because Epic does not expose the active mapping context list publicly

## License

MIT
