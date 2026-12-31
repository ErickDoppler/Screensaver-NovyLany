# Embroidery of the shirts

`src/world/ornament.cpp` composes a design; the shader `embroidery()` in `src/saver/shaders.hpp` draws its threads on the shirt.

## Architecture
garment → part (breast, collar, sleeve band, sleeve field, cuff) → band or panel → repeated motif → square of the cloth (thread, stitch) → threads.

- A design is one sheet of 256 × 448 squares: colour of the thread and kind of stitch. Its last row holds the stitch size and the size of every part.
- The village has 96 sheets (40 men's, 44 women's, 12 children's), made once at start and shared. A person's face number picks one, so the same person keeps the same shirt.
- Near: each thread is drawn (cross stitch, or laid stitch upright, level or slanted) with twist, height and a little sheen. Far: the sheet's smaller copies, so it does not shimmer.
- The same number, wearer and region give the same design again.

## Motif library
| family | how many | how made |
|---|---|---|
| geometric | 24 | by rule about the middle: stars, rhombs, crosses, whirls, hooks, rings |
| geometric borders | 12 | zigzag, meander, teeth, beads, checks, links, waves |
| flowers | 16 | drawn square by square: rose, poppy, cornflower, periwinkle, tulip, bell, daisy, guelder rose, sunflower, mallow, bud, lily, clover, aster, carnation, thistle |
| botanical borders | 12 | vine, hop, periwinkle, grape, oak, buds, rowan, fern, rose, wheat, cherry, ivy |
| central compositions | 12 | a heart, a frame, small figures at the corners |
| small supporting | 12 | mirrored both ways |

Breast: two upright bands, large figures, a broad panel or an edged opening, always the same to both sides. Sleeves: plain, a band, a band with a slant lattice, a band with stripes. Men's work is on breast, collar and cuffs; women's mostly on the sleeves; children's is restrained.

## Regional profiles
Polissia, Volyn, Kyiv, Chernihiv, Podillia, Hutsul, Pokuttia, Bukovyna, Lemko, Boyko, Zakarpattia, Central, Southern, Eastern. Each leans on: four palettes, the share of flowers, density, stitch, stitch size, and breast and sleeve compositions.

**These are inventions inspired by broad tendencies, not documented historical patterns.** No motif here was copied from a catalogued shirt, and no profile was checked against an ethnographic source. Do not present any of them as authentic.

## Laboratory
In the face laboratory, "Embroidery" at the top of the panel (code: `src/saver/labcloth.inl`).
- Views: worn (front, back, sleeve, collar, cuff; man, woman, child), the pieces laid flat, the sheet (the shirt's UV); colour, mask, height, normal, roughness and stitch maps.
- Controls: new design, composition, colours or motifs; region, palette, density, stitch and its size, breast and sleeve composition, motifs, which parts are worked, their height, thread colours.
- Save and load (`facelab/shirt_<seed>_<wearer><region>.vysh`; a different design is never written over), export of six PNG maps, compare with the design last saved or loaded.
- Script: `--lab-script "cloth; wear 1; d region 5; saveshirt; roundtrip; exportmaps"`.

Checked by script: the views, save and load (identical after a change in between), map export. Clicking the controls with a mouse was not tried.

## Tool
```
build\lanyfaces.exe sheet.png embroidery 20000              (check 20000 designs, draw one woman's shirt per region laid flat)
build\lanyfaces.exe one.png embroidery 1 <seed> <wearer 0-2> <region 0-13>   (one design, and its description)
```
Checks: breast symmetric, not empty, not over-full, nothing across the opening, parts inside their places, repeats inside the sheet, a cuff present.

## Measured (RTX 3080 Ti, 32 threads)
- 0.05 ms to compose one design; 20,000 of 20,000 passed the checks.
- 42 MB of sheets in memory; on the card about twice that (near and far copies).
- The effect on frame time was not measured.

## Not built from the instruction
- Saved designs are not yet worn by anyone in the village.
- Placement on shoulders, upper back and hem. The back of the shirt is plain.
- Stem, back, running and chain stitch; only cross and laid (satin) stitch.
- Checks for seams, holes, bleeding and stitch direction on the worn garment.
- Aprons and skirts keep their earlier patterns.
