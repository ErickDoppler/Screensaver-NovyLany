# Reference heads, and what was taken from them

The user provides sculpted heads in `docs/Models` (share-alike licence, as the user states; authors not named in the files).
**Only measurements and observations of form are used.** No vertex, texture or piece of those models is in the program or its build.
If `docs/Models` is ever published with the project, the models need their authors' credit and their own licence text beside them.

## Used so far (31 December 2026)

Women only: Woman2 to Woman5, OldLady1, OldLady2. Men's heads are to follow.

| Seen in the references | Changed in the formulas (`maker.hpp`, `head.cpp`) |
|---|---|
| The face is broad in front and turns to the side late | wide soft swelling over the outer cheeks (not for children) |
| Mouth and chin sit further back under the nose | less swelling over the teeth; mouth and chin set back |
| Narrower nose, steeper flanks, level underneath | tighter joins (softer for children), shorter columella, tip a little back |
| Forehead more upright | slight swelling high on the forehead |
| People differ far more from one another | larger travel of eye spacing and size, nose, mouth, chin, cheekbone, brow targets |

These apply to men as well until men's heads have been measured.

Later the same day: the shortening of a woman's lower face was moved below the mouth (it had pressed the lips from 16.6 to 12.9 mm; now 16.6, eyes to chin 104 mm).

## Still different

- The mouth is still a few millimetres forward of most references.
- Eyes spread less than in the references (width varies about 1 mm here, several mm there).
- The old women smile broadly, so their mouth and chin figures were not used.
- The landmarks were placed by eye on rendered pictures; take single figures as good to a few millimetres.

## Measuring again

Run from the project folder, with Python (no extra packages):

```powershell
.\build\lanyfaces.exe build\refheads\mine.txt dump 300
```

```powershell
python tools\refheads\run.py
```

```powershell
python tools\refheads\prof.py
```

`compare.py` draws references and ours side by side; `run.py` prints the table of measures; `prof.py` draws profile and cross-sections into `build\refheads`, the reference grey, ours black.
A new head needs one line in `fit.py`: how it is turned, and where its landmarks are in the picture (`ref.py view` makes the picture).

## Face surface fit (31 December 2026)

`tools/refheads/fitform.py` compares the front depth of the four young reference heads with ours and writes ten round swellings to `src/world/womanform.hpp`, applied to women at 0.55 strength (less at the chin, to keep faces from folding). No net of the reference heads is used. These numbers are derived from share-alike heads: check what that asks of the project before publishing it.

The faces are still far from the references: ridges down the cheeks, a wider jaw, smaller eyes and a harder nose.

## Surface from the references (31 December 2026)

This replaces the round-swelling fit above: `fitform.py` and `womanform.hpp` are gone. `tools/refheads/surface.py` averages the four young heads and writes `src/world/womansurface.hpp`, applied to young and old women; cheeks, brow and jaw are then smoothed on the mesh. Credits and licence: [Models-CREDITS.md](Models-CREDITS.md). `ref.py` now reads `docs/Models/Lady`.

Checks: 16 of 256 faces fail; `through`: smile L 2, smile R 2, lips pressed 18. The nose projection lower bound for women went from 9 to 7 mm, since the reference heads measure 2.7 to 12.1.

Noses: the nose tip and base are set a little above the reference average, and women's noses vary less in length (average 49.6 mm; the close-up face 56, was 59). Creases: the mesh is relaxed along the edges of the eye patch, for every head.

Open: a faint line below the inner eye corners and at the temples; noses of some faces still look long and pointed.

## Men, under-eye lines, nose (31 December 2026)

- `surface.py men` averages Man1, Man3Bearded, Man4 and Man5 into `src/world/mansurface.hpp` (young and old men). Chin and jaw width come from Man1, the only clean-shaven one. The other six models (big beards, hats, glasses) are not used.
- The under-lid trough and the groove by the inner eye corner are filled for every head.
- Under the nose tip the mesh is evened.
- **Not done: the nose has no nostril openings and its edges are still sharp.** A finer mesh with the nose laid out from cross-sections gave hollows and round edges but left a dark fold from the wings across the cheeks, so it was taken out. The likely fix is to rebuild the net around the nose and upper lip in `head.cpp` itself.

Current checks: 9 of 256 faces fail; `through`: lips pressed 48 edges (was 18). One man's moustache was seen standing off the face.

### Nose rebuild, second attempt (31 December 2026): not kept

Flattening the old nose out and raising a new one removed the fold across the cheeks, but the underside came out as one dark slot and 35 of 64 faces failed. The reason: the grid ends at the mouth patch (row 44) only about 10 mm below the nose tip, and the mouth patch there lies far back. A real fix has to move that boundary or remake the mouth patch and upper lip together with the nose.

## GNM Head trial (31 December 2026)

Rendered beside our heads with the same software renderer (`shots/gnm/`). GNM has real nostrils, soft noses, natural lips and ears, and is clearly better than ours. 17,821 points, 253 identity and 383 expression shapes, eyes (hide the clear cornea when drawing without transparency), teeth, tongue. Eye centres are 30.8 mm from the middle (ours 31.5), so the scale matches. Random identity numbers give no control over sex, age or origin: that needs GNM's sampler file (`identity_decoder_model.npz`, not downloaded). Children not tested. Not yet in the game.

### With the sampler (31 December 2026)

- Sampler input: 64 random numbers, sex (female, male), origin (Middle Eastern, Asian, White, Black). Nothing for age.
- Men (White) look convincing. Women read broad in the jaw when bald; a spread of 0.55 is calmer than 1.0. Judge again with hair.
- Children: none in the controls. A crude proportion change of our own (shorter lower face, smaller nose and chin, rounder skull) on GNM heads looked childlike. Old age: not tried; it needs our own folds.
- Expressions: the model's components work. Eye components 001 (both eyes, -3) close the lids (a sliver of eyeball still shows, so the amount needs fitting); lower-face components pucker, press and shift the mouth. Named expressions need the expression sampler (not downloaded).

## 31 December 2026: the head is now GNM

The user chose Google's GNM Head in place of the head built here. The surfaces averaged from the reference models are removed; what is written above about them describes earlier builds. See [Models-CREDITS.md](Models-CREDITS.md) and `tools/gnm/convert.py`.
