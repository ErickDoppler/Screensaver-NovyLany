# Fix records

Each entry: what was wrong, what changed, how it was checked, what is still open.

## 2026-12-31: hair, lips and faces

| Item | Result | Checked |
|---|---|---|
| Head hair looked like clay | Drawn as fine strands over thin cores | Heads from four sides |
| Forelock and plait floated off shaved heads | Rooted on the scalp; stubble fades into the skin | Four sides |
| Skin notch and black wall under the bowl fringe | Thick cap replaced by one thin sheet and layered locks (`bowlBacking`) | Front, half, side, back |
| Priest's cap | Deeper and tilted | Front, half, side |
| "Fish" lips | Lip surface sculpted (`head.cpp`), outline with a bow drawn in the shader, eight lip forms after the lip atlas | Close-ups from front, half, side |
| Faces alike | Test views had used one face number for every head; spread of proportions raised from 1.15 to 1.22 | Six face numbers each for women and men |

Checks: `lanyfaces neck` 0 failed. `lanyfaces x judge 256`: 17 faces fail, all "lips: flat" (thinner than its 5 mm floor); not retuned, because the atlas has thin lips too.

Nano Banana was not used: the user's atlases covered the forms in question.

## 2026-12-31: plaits

| Item | Result | Checked |
|---|---|---|
| Plaits looked like flat woven blocks | Each strand is a bundle of 52 twisting hairs, full where it lies over and drawn in where it dives under | Crown, coil, wreath, two braids, Cossack side plait |
| Hair under them looked like cloth | Combed hair by hair from the parting; the cap beneath is one even colour | Front, half, side, back |

## 2026-12-31: Cossack forelock

| Item | Result | Checked |
|---|---|---|
| The Zaporozhets braid down the back read as a foreign queue | Replaced by a broad loose lock after six reference photos and pictures, narrowing to a curled point; the atlas's braided form is not used | Front, half, side, back; both Cossacks |

## Open

- Plaiting and combing add about 2.7 million triangles and 1 s of startup; frame rate not measured.
- Some face numbers give a heavy, upturned-nosed face (seen: old woman, `25:9`).
- The wave cut's front stands off like a flap.
- A blue-grey sheen can show inside the bowl cut at the temple.
- Not tested: walking and head turns with beards and braids, frame rate, far detail levels.
