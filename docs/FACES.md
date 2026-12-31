# Faces: what is built, and the Face Laboratory

State on 31 December 2026. **The system works; the faces themselves are not yet good enough** (see "Not done").

## Built and used by the game

| Part | Where | What |
|---|---|---|
| Head mesh | `src/world/gnmhead.bin`, `src/world/head.cpp` | GNM Head (Apache 2.0) converted by `tools/gnm/convert.py`: 15,933 corners; 31,584 / 7,000 / 1,799 triangles at three distances |
| Identity and expression | the same | 52 identity and 33 expression morph targets, mixed on the graphics card. 45 measures are directions in GNM's own space of heads; woman, child, old age, lids and jaw are made by the converter |
| A person's face | `src/world/face.cpp` | from a seed: sex, age, child, one of nine base types, bounded measures |
| Skin, eyes, lips, brows, hair | `src/saver/shaders.hpp` | colour and roughness by region, a likeness of light under the skin |
| Laboratory | `src/saver/lab.cpp` | looks at the same heads, with the same shaders, as the village |

### Parameters

- **Head:** width, height, depth; forehead height and width; temples; face length, midface length.
- **Cheeks and jaw:** cheekbone width and prominence; cheek and lower cheek fullness; jaw width and angle; chin width, height, projection, dimple; neck thickness.
- **Eyes:** size, spacing, depth, slant, socket depth, upper lid, lower lid, brow ridge, brow height.
- **Nose:** length, width, bridge height and curve, tip projection, width and turn, nostril width.
- **Mouth:** width, upper lip, lower lip, Cupid's bow, projection, philtrum, curve.
- **Ears:** size, how far out, angle, lobe, folds.
- **Body kind:** woman, child, old man, old woman.
- **Expressions:** blink, squint, widen (left, right), lids down; brows up and down (left, right), inner up, together; nose wrinkle; smile, frown, corner out (left, right); lips open, close, pressed, pucker; upper lip up, lower lip down; cheeks up (left, right), puff, suck; jaw open, left, right.
- **Gaze** (up, down, left, right) turns the eyeballs; it is not a morph target.
- **Not separate controls:** nostril shape, mouth height, ear attachment apart from the lobe.
- "Lips close" acts only against an open jaw: shut lips cannot close further.

## The laboratory

```powershell
.\build\NovyLany.exe --lab
```

| To | Do |
|---|---|
| Turn, zoom, move | drag with the left button; wheel; drag with the right button |
| Look at one face | double click, or Enter; arrows go to the next |
| Leave | Esc |

The panel gives: 8 to 48 faces; fixed angles; nine lights; views (shaded, wireframe, lines over, normals, UV, deformation, stress, density, base colour, roughness, specular, scatter); landmarks with measures taken from the mesh; hair and dress; moods and every expression slider; all identity sliders; randomise, duplicate, compare, save, load, export, import, reset; approve and check a baseline.

Files go to `facelab\` under the folder it is started from: `face_<seed>.face`, `crowd_<number>.faces`, `rejected.txt`, `report.txt`, `baseline.txt`. A baseline that exists is never written over.

For repeatable pictures, without touching the mouse:

```powershell
.\build\NovyLany.exe --hidden --mute --lab-script "count 32; dump front.png; angle 1; dump three_quarter.png; angle 3; dump profile.png; report"
```

## Checks and measurements

| | |
|---|---|
| At rest | about 20 edges through the skin, at the lips |
| Reference heads | proportions fitted to sculpted heads: [FACE-REFERENCES.md](FACE-REFERENCES.md) |
| Automatic rejection, seeds from 1000 | 6 of 64; 15 of 256 (flat lips, short nose, eye ahead of the brow, one with inverted faces). The old head: 3 of 64, 9 of 256 |
| Demonstration crowd of 32 | none rejected; a rejected face is shown in red and listed in the report |
| Frame time in the laboratory, 1920 x 1080, RTX 3080 Ti | 8 to 27 ms, for 8 to 32 heads |

Rejection is a report. The laboratory never drops a face, and the village does not filter by it.

## Eyes, against docs/EYES-SPEC.md (31 December 2026)

Visual references from the user: a section of the lids and ball, a close photograph, a lid-loop topology and a diagram of the soft forms around the socket. What was taken from them: the lid has thickness and a pink inner rim; the upper lid covers the top of the iris; a clear fold lies above it; lashes are long and curled above, short and sparse below; a pad sits under the brow and a shallow hollow rings the socket. The pictures are not kept in the project.

Built:
- A ball of about 24 mm (it now differs very little from person to person), a clear front standing out from it, the iris seen at its own depth behind, ragged inner ring, fibres, dark rim, a pupil that widens in the dark.
- Lids with a thick edge, a lower waterline, the fold (shaped and shaded), a tear caruncle and the membrane behind it.
- Lashes as geometry (six to a step above, two below), in the nearest detail only.
- Both eyes turned to one near point; a blink that closes the lids by each corner's own distance from the ball's axis.
- Lab script: `gaze x y`.

Looked at: front, three-quarter, blink, half blink, squint, gaze to the side and up, a grid of 16.

Not done, or weak:
- At three-quarter view the inner corner still shows a slight hollow.
- Brows are still painted, not built.
- The socket has no modelled bone; the soft forms are two small swellings, not the three masses of the diagram.
- No eye inspection mode or eye parameter panel in the lab, no eye grid of 24, no automatic eye checks or log.
- Eye variation and age changes are only what the head parameters already give.
- Squint, wide, down and sideways were not checked on every kind of face; men and children were seen only in the grid.

## Not done

- **After the change to GNM (31 December 2026):** looked at in the laboratory and the village: front, three-quarter, blink, three moods, jaw open, a child, an old man, grown people with hats, kerchiefs, hair and beards. Not looked at: every expression and measure one by one, profiles, the far forms close up.
- GNM's own expression shapes are not used (not downloaded): expressions are carried over from the old head.
- Children and old age are this project's own shaping; GNM has no age control.
- Moustaches are still ragged; painted brows are still painted; upper teeth hardly show with the jaw open.
- Never tried on Intel or AMD graphics.
- **Cats** were turned down and are no longer put in the village; they have not been made again. Dog, poultry and oxen have not been looked over.
