# PlugMacroRack

Bitwig-style macros for REAPER, per plug-in **and** global. A VST3 that sits on a track and controls the other plug-ins in that track's FX chain.

- **Plug-in cards**: add plug-ins from the chain (`ADD PLUGIN FROM CHAIN +`), then pick which parameters show up on each card (search box, up to 32 per card; 6 visible, scroll inside the card for more).
- **2 plug-in macros per card** that only control that plug-in.
- **4 global macros** that control any card parameter, and can push any plug-in macro too.
- **Stacking**: one parameter can sit on its plug-in macro and on global macros at the same time; the movements add up.
- Every macro has the MacroRack modulators: Off / LFO / ADSR / Follower.
- Ranges like MacroRack: select a macro, then drag the white (start) and gold (end) dots on any parameter knob. Right-click for invert, exact values, curve.

## Using it

1. Put PlugMacroRack on a track (first in the chain is tidiest, but anywhere works).
2. `ADD PLUGIN FROM CHAIN +` and choose a plug-in. The parameter list opens: click the ones you want on the card.
   - Or turn on `TOUCH TO ADD` and move knobs in the plug-in's own window.
3. Click `ASSIGN` on a macro, then click knobs on the cards (or move knobs in a plug-in's window). Click `DONE` (or press Esc).
   - Global macro in assign mode: clicking a plug-in macro links it (drag its gold dot to set how far the global pushes it).
4. Click a macro to select it: its ranges appear on the knobs and its modulator shows at the bottom.

| Do this | To |
|---|---|
| Drag a parameter knob | change its value (with links: the resting value, every range moves with it) |
| Drag the white / gold dot | start / end of the selected macro's range |
| Shift + drag | fine |
| Double-click a dot | type exact values |
| Double-click a card title | open the plug-in's window |
| Double-click a macro name | rename |
| Right-click anything | more options |

## Notes

- REAPER only for controlling plug-ins (it uses REAPER's parameter links). In other hosts the macros and modulators still work as automation.
- One PlugMacroRack per track. It works fine next to MacroRack.
- Up to 12 cards and 64 linked parameters.
- Automation lanes are called "Global 1-4" and "Card N Macro A/B" (N = the card's slot, not its position).
- Presets (`SAVE AS` / `LOAD`) store modulators, names and knob positions. Cards and links belong to the track and are saved with the project.

## Build

GitHub Actions builds the Windows VST3 on every push (artifact + "latest" release for PluginUpdater).
Locally: `cmake -B build -A x64 && cmake --build build --config Release --target PlugMacroRack_VST3`
