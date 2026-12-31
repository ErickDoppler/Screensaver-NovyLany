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

## Faces alike, flat skin, no thin people (2026-12-31)
Report: "faces DIFFER / no skinny people / no skin on any face - just the color / same person", and make proper colours.
- Cause of the sameness: the converter projected the slider directions out of the 12 likeness targets, leaving about 0.6 mm of movement.
  Projection removed; likenesses now move 1-3 mm rms. They are smoothed in head.cpp (30 passes) so their ripples do not fold the fine triangles.
- Build: `buildOf(seed)` in face.cpp; about one person in three is thin. It drives the face (cheeks, neck, sockets, temples) and body breadth and limbs.
- Skin: redness, weather tan, blotches, pores, veins, folds, freckles and stubble strong enough to see at arm's length; hands take the face's tone.
- Colour: brows and stubble follow the head hair; both Cossacks dark-haired. Forelock fuller, ending in a curled point.
- Teeth set further back and shaded (white line at shut lips).
- Checks: `lanyfaces neck` 0 failed; `judge 256`: 26 faces fail something (16 flat lips, 7 folded triangles, 2 jaw width, 1 stretched;
  before this change: 17, all flat lips). NovyLany.exe and .scr identical.
- Looked at: bare heads from front, half, side (and back for the Cossacks), close-ups, one row of women in the street. Nano Banana not used.
- Open: 7 of 256 seeds still fold a few triangles; forelock flatter and smoother than wet hair in the photos; thinness is mild on clothed
  bodies; plaits look blocky close up; men's thin-body row and walking not checked; frame rate not measured.

## Faces that fail, noses, brows, thin bodies, forelock (2026-12-31, later)
Standing rule from the user: always control results against references (`docs/images`, `docs/people`, the photos sent in chat).
- Failing faces 26 -> 4 of 256. Lips: likenesses and other measures may no longer press them thin.
- Noses: the model's nose measures hardly differed, and drawn further they reshaped mouth and eyes. Replaced in head.cpp by sculpted local shapes.
  Compared with the profiles in the lip and male haircut atlases.
- Brows: per person length, spacing, height, arch, tail and weight; lower, on the ridge. Compared with the young-man, elder and blacksmith sheets.
- Hands take the face's skin tone again; brows grey with the hair.
- Thin people: narrower torso, limbs, shoulders and stance. Compared with the young-man sheet.
- Forelock: eight separate strands of uneven length and stray hairs. Compared with the barber photo and the painting.
- Restored after a wrong try: clamps and damping meant to remove East Asian eye forms narrowed the faces and did not remove them.
- Open: some seeds still give East Asian eye forms (for example cast 0, face 333; the nose-tip and mouth settings carry it); faint shadow patches
  on cheeks at middle distance; braids blocky close up; walking and frame rate not checked. Nano Banana not used.

## Bowl cut and women's footwear (2026-12-31, later)
- Bowl cut looked like a helmet: the step clearing the old cap also deleted every strand above the fringe, so only the smooth backing and the
  strand tips showed. Fixed; the cut is now clumps with their own depth, wave and length. Compared with "Pid Makytru" in docs/images
  (male hairstyles). Open: rounder than the atlas, ears less covered, nape nearly bare.
- Women's footwear rebuilt (src/world/footwear.hpp) after the user's female footwear atlas (sent in chat): postoly and lychaky over foot-cloths
  with crossing cords, laced and buttoned ankle boots, tooled low shoes, red and brown high boots; welts, heels, seams.
  Left out: winter valianky (the scene is summer). Open: lychaky weave is coarse, soles not seen from below, walking not checked.
  Men's footwear unchanged. Nano Banana not used.
