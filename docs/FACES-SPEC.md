# The face instruction (from the user, 31 December 2026), shortened to what must be kept

Aim: attractive, ordinary, recognisably human faces; stylised realism. Correct anatomy first, then attractive, then diverse, then animated.
Never more polygons, textures or randomness in place of anatomy. No anime, doll, mannequin, plastic, caricature.

1. **Assess first**: head geometry, normals, UV, skeleton, skin shader, how faces are made, why they look unnatural. Keep what works; one modular part of the existing generator, no second renderer.
2. **Skull**: frontal, temporal, parietal, occipital, brow ridge, cheekbones, maxilla, mandible, chin. No ball, box, flat forehead, pointed chin, sharp jaw corner, narrow temples.
3. **Proportions** (a start, not a law): eyes at half the head's height; one eye between the eyes; nose as wide as the space between the inner corners; mouth to the irises; ears from brow to nose base; forehead, middle and lower face balanced.
4. **Cheeks**: zygoma, buccal fat, nasolabial region, passing into the jaw. **Jaw**: narrow, broad, square, round, soft, strong; chin recessed or prominent, never extreme.
5. **Eyes, the highest priority**: ball in its socket, iris, pupil, sclera (not white), lids with thickness that follow the ball and cover the top of the iris, both corners, brow and ridge. Blink, squint, widen. Both eyes meet on one target; never crossed or parted. Moist, not marble.
6. **Nose**: root, bridge, back, tip, wings, recessed nostrils, columella; straight, convex, concave, broad, narrow, short, long, up- and downturned, round or defined tip.
7. **Mouth**: both lips, Cupid's bow, philtrum, corners, vermilion border, opening. Neutral is neutral; no standing smile, no lipstick outline.
8. **Ears**: helix, antihelix, tragus, antitragus, concha, lobe; size, angle, how far out.
9. **Measures in three ranks**: head width/height/depth, forehead, cheekbones, jaw width/angle, chin, face and midface length; then eyes (spacing, size, slant, depth, lids), brows, nose, mouth, lips, ears; then cheeks, folds, lines, dimple, freckles, moles, scars, pores, asymmetry. Correlated, bounded, from one seed that is kept.
10. **Asymmetry**: brows, lid openings, cheeks, mouth corners, nostrils, jaw; subtle, anatomical.
11. **Age and sex** change the shape itself, several proportions together, and never as caricature. Children: short midface, small jaw and nose, full cheeks. Old: less fat, more bone, folds, lids, sagging jaw and neck.
12. **Skin**: roughness by region, subsurface or its likeness, colour by region (cheeks, nose, ears, lips, forehead, sockets), pores; no red patches, no coarse noise; young skin smooth.
13. **Topology** fit to move; no long thin triangles by the eyes, no seams, no pinching.
14. **Controls**: blink L/R, look, squint, widen; brows up/down L/R, inner up, compress; smile, frown, open, upper lip up, lower lip down, corners, press; cheeks raise, compress, puff; jaw open, side. Test: neutral, slight smile, broad smile, sad, angry, surprised, disgusted, afraid, concentrating, talking.
15. **Hair**: hairlines on the skull, no helmet; densities, colours, straight, wavy, curly, braids, beards; brows with volume, no black strips.
16. **Light**: bright day, overcast, warm and cold indoor, sunset, night, side, front. No dark rings.
17. **Test**: at least 24 faces (12 men, 12 women), ages, skins, hair; front, three-quarter, side; expressions. Reject: crossed eyes, bulging eyes, no lids, flat lips, pointed chin, loose nose, flat profile, long neck, bad jaw, meshes through one another, distortion, plastic, standing smile, unequal eyes, a different person from another side.
18. **Many people**: shared meshes, morphs, instances, less detail with distance without broken silhouettes.
19. **Stages**, each tested before the next: base face; features; skin; variation; age and sex; rig; hair; people in the world; quality; speed.
20. **To hand over**: changed files, architecture, table of measures, test scene and results, known limits, speed.

# The second instruction (31 December 2026), shortened

**Three systems and a laboratory, really built and used by the game itself.**

- **Base mesh**: one coherent head with its own topology: loops about eyes, lids, mouth, nostrils; lips that part; jaw and cheeks that move without pinching. One vertex order for all. Checked by itself for: degenerate triangles, bad normals, inverted faces, non-manifold edges, self-intersection, gaps, loose parts, excessive deformation, bad UV. Shown as: wireframe, normals, UV, density, stress. Good from front, side, three-quarter, above, below, before anything is made at random.
- **Identity targets**: head width/height/depth, forehead height/width, temples, face and midface length; cheekbone width/prominence, cheek and lower cheek fullness, jaw width/angle, chin width/height/projection; eye size, spacing, depth, slant, socket, upper lid, lower lid, brow ridge; nose length, width, bridge height, bridge curve, tip projection, tip width, nostril width/shape; mouth width/height, upper lip, lower lip, bow, projection, philtrum; ear size, projection, angle, lobe, attachment. All bounded; grouped; dependent on one another (head width moves landmarks, nose width the nostrils, age many things at once).
- **Expression targets**: blink, squint, widen L/R; look; brows up/down L/R, inner up, compress; smile, frown L/R, open, close, upper lip up, lower lip down, press, corners; cheeks up L/R, puff, compress; jaw open, close, left, right. **Presets**: neutral (the rest), slight, friendly and broad smile, sadness, anger, surprise, disgust, fear, concentration, suspicion, fatigue, talking. Combinations tested.
- **Identity kept**: seed, base face type, targets, age, skin, asymmetry, features; saved and loaded exactly.
- **Skin**: diffuse, specular, roughness by region, subsurface (ears, nose, cheeks, lips, lids; never lit from inside), normal and micro-normal, colour by region and age, broad tones and undertones. Diagnostics: base colour, normal, roughness, specular, subsurface.
- **FACE LABORATORY**: permanent, in the game, on the game's own assets. Grid of 8/16/32/48 or any number (32 by default), equal scale, light, distance; zoom, pan, orbit, reset. One face large with seven views and free turning. Panel: general, head, eyes, nose, mouth, jaw and cheeks, skin, asymmetry; immediate. Expressions side by side, cycling, single sliders. Lights: studio, bright, overcast, warm, cold, sunset, low. Technical: shaded, wire, wire over shaded, normals, UV, morph deformation, skin diagnostics, landmarks (from the geometry itself). Identity: save, load, duplicate, compare, reset, export, import.
- **Quality control**: at least 32 faces judged; rejections written down with id, seed, category, measures, never dropped silently. A baseline for regression, never overwritten by itself.
- **Production**: the laboratory's face is the village's face: neck, proportions, light, hair, movement, detail with distance. Resources freed.
- **Order**: base mesh, topology, targets, skin, laboratory, population, controls, expressions, diagnostics, quality, the game, speed.
- **Rules**: no second architecture, no random vertex shifting, no fakes, no dead controls, no placeholders; blockers reported exactly.
- **Hand over**: a demonstration of at least 32 faces, front, three-quarter and profile; documents of the measures and of the laboratory; speed.

The final test is how good the people look, not how many targets there are.
