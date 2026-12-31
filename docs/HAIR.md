# Hair, moustaches and beards

The styles follow reference atlases of the village's people. The geometry is our own (`src/world/hairdo.hpp`), built on each head's surface.

## Colour and greying
- Young hair runs from pale brown to jet black. Nobody is blonde.
- Grey comes strand by strand: a first pale one about forty, all pale by sixty-five (`Maker::greyness`). Where strands lie too close to tell apart (beards, moustaches), the pale ones salt the colour (`Maker::salted`).

## Women
Two plaits with ribbons; several plaits with a wreath of flowers; a plait laid round as a crown with a coil behind; a married woman's hair tucked under her kerchief.

## Men's cuts
Parted crop (Pid Polku), bowl (Pid Makytru), deep bowl (Pid Horshchyk), shaved with a forelock (Oseledets), shaved with a tuft and long plait (Zaporozhets), swept front wave (Chub), curls (Kudriavyi), an elder's swept-back hair (Muzhytskyi).

## Moustaches (men without beards)
One growth from tip to tip, with loose hairs lying along it.
| Cut | Worn by default |
|---|---|
| Trimmed (Molodeche) | young men |
| Bushy (Chumatske) | the middle years |
| Swept, silver (Sivyi Vus) | the old |
| Long drooping (Kozatskyi) | Cossack cuts |

## Beards (each with its own moustache, grown into it)
Short squared (Kozatska), full village (Silska), long clerical (Dukhovna), forked artisan (Kovalshcha). A shell over the face's surface, a rounded mass below the chin, and loose hairs over both. The moustache cuts above do not apply to a bearded man.

## Looking at them
`MC_HEADS="3,5,16,12"` shows heads alone (`MC_BACK=1` adds the view from behind, `MC_BARE=1` takes hats off). Heads-alone view folds away everything on the body's bones, so a long beard looks cut short there: see it dressed with `MC_CAST=16 MC_MANY=1`.

## Not done
- A long beard follows the head at its root and the chest at its tip; it has not been checked in walking or with the head turned far.
