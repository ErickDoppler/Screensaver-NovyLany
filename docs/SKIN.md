# Skin: what is built, against docs/SKIN-SPEC.md

State on 31 December 2026.

## How it works

The face's skin is worked out in the shader for every pixel (`src/saver/shaders.hpp`, the `m == 26` branch), from the place on the head before any shape or expression is applied. So features stay with the skin as the face moves, there are no seams, and the same person always gets the same skin (from the face's seed and settings). No texture images are generated or stored.

| Layer | What it does |
|---|---|
| Tone | the face's skin colour, turned by the seed between warm, neutral, cool and olive |
| Regions | redness of nose, cheeks, ears and chin; a yellower forehead; darker sockets; neck paler |
| Uneven colour | three scales of mottling, redness apart from lightness |
| Freckles, moles, blemishes | from the freckle setting and the seed; moles few; blemishes fade with age |
| Age | brown spots, a greyer and rougher skin |
| Lines | forehead, between the brows, outer eye corners, under the eyes, nose to mouth, lips, neck; from about age 0.3, different on each face |
| Pores and grain | by region; none on the lips, hardly any round the eyes |
| Lips | their own colour, gloss and upright folds |
| Relief and gloss | a bump normal from all the heights; oily nose and brow, drier cheeks |

Fine layers fade out as a pixel grows larger than they are, so they do not sparkle at a distance.

Settings in the lab (Skin tab): colour, roughness, pores and lines, freckles, blush; age under General. Lab script: `skin r g b`, `light N`.

Face checks with this build: 9 of 256 faces fail.

## Looked at

Young and old faces close up, a grid of 16, one very dark and one very light colour under bright sun, village faces.

## Not built (of the specification)

- Texture maps (albedo, normal, roughness, ambient occlusion, thickness, masks), a UV layout for them, padding, mipmaps, compression, caching, export and import.
- Any skin below the neck: hands, arms, legs and feet still use the older plain skin.
- A skin laboratory: map views, per-layer switches and controls, seam and mipmap inspection.
- Automatic skin quality tests.
- Performance was not measured properly.
- Freckles on a face were not looked at closely; undertones were not compared side by side; lights other than studio and sun were photographed but not examined.
