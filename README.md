# PlugMacroRack

Bitwig-style macros for REAPER, per plug-in **and** global. A VST3 that sits on a track and controls the other plug-ins in that track's FX chain.

- **Plug-in cards**: add plug-ins from the chain (`ADD PLUGIN FROM CHAIN +`), then pick which parameters show up on each card (search box, up to 32 per card). Each parameter is a slider; 10 show at once, scroll inside the card for more.
- **4 global macros** that control any card parameter.
- **Stacking**: one parameter can sit on several macros at the same time; the movements add up.
- Every macro has the MacroRack modulators: Off / LFO / ADSR / Follower.
- Ranges: select a macro, then drag the white (start) and gold (end) handles on any slider. Right-click for invert, exact values, curve.

## Using it

1. Put PlugMacroRack on a track (first in the chain is tidiest, but anywhere works).
2. `ADD PLUGIN FROM CHAIN +` and choose a plug-in. The parameter list opens: click the ones you want on the card.
   - Or turn on `TOUCH TO ADD` and move knobs in the plug-in's own window.
3. Click `ASSIGN` on a macro, then click sliders on the cards (or move knobs in a plug-in's window). Click `DONE` (or press Esc).
4. Click a macro to select it: its ranges appear on the sliders and its modulator shows at the bottom.

| Do this | To |
|---|---|
| Drag a slider left/right | change its value (with links: the resting value, every range moves with it) |
| Drag the white / gold handle | start / end of the selected macro's range |
| Shift + drag | fine |
| Double-click a slider / handle | type an exact value / range |
| Double-click a card title | open the plug-in's window |
| Double-click a macro name | rename |
| Right-click anything | more options |

## Notes

- REAPER only for controlling plug-ins (it uses REAPER's parameter links). In other hosts the macros and modulators still work as automation.
- One PlugMacroRack per track. It works fine next to MacroRack.
- Up to 12 cards and 64 linked parameters.
- The global macros sit right under the cards; when the cards need more room than the window has, they scroll.
- A linked parameter follows PlugMacroRack: turning it in the plug-in's own window (or loading a plug-in preset) snaps it back. Change it on the card instead.
- Presets (`SAVE AS` / `LOAD`) store modulators, names and knob positions. Cards and links belong to the track and are saved with the project.

## Build

GitHub Actions builds the Windows VST3 on every push (artifact + "latest" release for PluginUpdater).
Locally: `cmake -B build -A x64 && cmake --build build --config Release --target PlugMacroRack_VST3`
