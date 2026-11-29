OStim Keep Heels v1.0.0

Purpose
Prevent OStim from unequipping currently worn high heels that expose live HH_OFFSET data.

Scope
- Player and NPC actors are supported.
- Only native UnequipItem calls whose immediate caller is inside OStim.dll are intercepted.
- The requested armor must be the actor's currently worn Feet armor.
- The actor must have loaded 3D and a valid live HH_OFFSET value.
- Normal footwear, manual unequip actions, and unequip calls from other mods are not blocked.

Not included
- No heel alignment correction.
- No skeleton, animation, root, body, or RaceMenu transforms.

Build
CommonLibSSE-NG + MinHook, MSVC x64.
