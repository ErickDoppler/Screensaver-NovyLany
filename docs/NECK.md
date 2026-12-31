# The neck

How the people's necks are made, set, moved and checked. The work follows the neck specification; what of it is not done is under **Known limitations**.

![Views](neck/views.png)

## Architecture

| What | Where |
|---|---|
| The surface: GNM Head's own neck, untouched | `tools/gnm/convert.py` (`NECK_EDITS = False`) |
| Upper chest, shoulders and collarbones carried on from the head's open rim | `convert.py`, `bust()` |
| Twelve neck shapes | `convert.py`, `neck_deltas()` |
| Whose neck it is, and how far each shape goes | `src/world/neck.hpp` |
| The two joints | `src/world/body.hpp`, `bonesOf` |
| Which skin follows which bone | `src/world/people.cpp`, `headModel` |
| Creases and grain of the skin; keeping the shoulders inside the shirt | `src/saver/shaders.hpp` |
| The laboratory | `src/saver/labneck.inl` |
| The checks | `tools/faces.cpp` (`lanyfaces neck`) |

Head, neck and upper chest are one net, so there is no ring where they meet. The village and the laboratory draw the same net with the same code.

An earlier attempt reshaped the neck's surface itself (drawing it in, adding cords, smoothing). It made folds and notches and looked worse than the source, so it is switched off. Everything now is added as shapes on the source surface.

## The record of a neck (`NeckProfile`)

The same number, sex, age and build always give the same neck. A person's number is the number of their face.

| Name in the laboratory | Range | What it does |
|---|---|---|
| age, years | 1 to 90 | child, grown, old: length, girth, creases, slack skin |
| womanliness | 0 to 1 | less girth, less larynx |
| body build | -1 to 1 | soft tissue, under the chin, nape |
| muscle | 0 to 1 | girth in men, side muscles, trapezius |
| length | -1 to 1 | 10 mm either way |
| width, depth, circumference | -1 to 1 | girth |
| cervical curve | -1 to 1 | how far the neck's middle stands back |
| lower flare | -1 to 1 | how it spreads at its foot |
| side muscles | -1 to 1 | the sternocleidomastoid; nothing is added at rest |
| trapezius | -1 to 1 | the slope to the shoulder |
| larynx | -1 to 1 | the laryngeal prominence |
| under the chin | -1 to 1 | the submental fill |
| nape | -1 to 1 | fullness behind |
| slack skin | 0 to 1 | the two bands of an old neck |
| unevenness | -1 to 1 | one side against the other |
| soft tissue | -1 to 1 | flesh under the skin |
| skin spring, creases, skin grain | 0 to 1 | the surface |

`neckOf` draws the unset measures about the middle and ties them to age, sex and build (a lean muscular neck shows more muscle; an old one has slacker skin).

## Sizes by sex and age

Grown people aim near ANSUR II (US Army, 2012: neck 398 mm round for men, 330 for women; soldiers, so the targets here are a little lower for men and women of a farming village). A child of 8 aims at about 270 mm; that figure is from a search summary of a children's survey that was not read in full, so it is the least certain.

Measured by `lanyfaces neck` on the game's own data: man of 30, 392 mm; woman of 30, 329 mm; child of 8, 257 mm.

A child is not a small grown-up: the head is larger for the body, the neck narrower and about 26 mm shorter, with no side muscle, no larynx, fuller under the chin.

![Build, sex and age](neck/proportions.png)

## Animation

Two bones share every turn and nod:

| Joint | Place (from the throat's root; z backwards) | Share of a turn | Share of a nod |
|---|---|---|---|
| lower, at the seventh cervical vertebra (`BNeck`) | 40 mm up, 30 mm back | 45% | 50% |
| upper, under the skull (`BHead`) | 142 mm up, 12 mm back | 55% | 50% |

The pose's `turn` and `nod` drive both; nothing that uses the pose had to change. At rest the two bones are identical, so the figure stands exactly as it was made.

The head's net gives over from skull to neck along a line from under the jaw up to the nape, and from neck to chest over the neck's foot. Collars follow the neck bone, not the skull.

![Turning and nodding](neck/movement.png)

## The laboratory

`NovyLany.exe --lab`, tab **Neck**: front, side, three-quarter, rear, close, hand and body views; one neck, six ages, or six builds; bare or dressed; shaded, wireframe, normals or UV; turn and nod sliders; every measure above; randomise, save, load.

For scripts: `neck`, `nview 0..6`, `ncompare 0..2`, `nworn 0..1`, `npose <turn> <nod>`, `nset <value> <name>`, `nseed <n>`, `nsave`, `nroundtrip`, `dump <file>`.

Examples saved by the laboratory: [neck/examples](neck/examples).

## Checks

`build\lanyfaces.exe neck`; its last results are in [neck/check-results.txt](neck/check-results.txt):

- girth of a man, a woman and a child, the mean of 40 faces each;
- triangles turned inside out by the neck shapes over 600 people (the limit is 4 in any one; the worst now has 1);
- the same number gives the same neck, and a saved one reads back;
- how far the head is lowered;
- the two joints at rest and in a turn.

The converter also prints folded triangles for four extreme sets of shapes (all 0).

The face checks (`lanyfaces x judge 256`) fail 9 of 256 faces; 11 before this work.

## Cost

On an RTX 3080 Ti at 1920 x 1080, with three people standing 1.9 m from the camera: median frame 6.15 ms before the chest and joints, 6.67 ms after (116 to 110 frames a second). A neck's measures take well under a microsecond to work out.

## Known limitations

- **No muscles are simulated.** The side muscles and trapezius are shapes added to a surface; there are no separate muscles, hyoid or vertebrae, and they do not bulge or slide as the head moves.
- **Two joints, not seven vertebrae.** No sideways tilt of the head, no shrug, no swallowing.
- **No infant.** The youngest head is the child's.
- **The body below the collar is clothes only.** The upper chest and shoulders are real skin in the laboratory; under a shirt the shader squeezes them into the collar.
- **The chest is simple.** A faint line can show on the shoulder's slope from the side, and the collarbones are smoother than a lean person's.
- **Creases are drawn, not modelled**, and are kept faint.
- **Skin colour** comes from the shader; there are no photographic textures.
- **Child measures** rest on weaker sources than the grown ones, and chin-to-breastbone length is not checked by number.
- **Hands** were resized in the same work: by the code's dimensions they are 193 mm (men) and 176 mm (women) long against ANSUR II's 193 and 181. This is not yet checked on the built mesh.
- **Hair** (an older fault, not the neck's): a notch shows above the ear and the hairline is high.

## Sources

- ANSUR II, Natick report TR-15/007: https://tools.openlab.psu.edu/publicData/ANSURII-TR15-007.pdf
- Anny, an open body model with continuous age, sex, height and weight (NAVER; code Apache 2.0): https://github.com/naver/anny, https://arxiv.org/html/2511.03589v2. Its way of treating age and sex as continuous measures was followed; none of its data is used.
- GNM Head (Google, Apache 2.0): the surface itself. [Models-CREDITS.md](Models-CREDITS.md).
