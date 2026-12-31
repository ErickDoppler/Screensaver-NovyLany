# Skin texture specification (from the user, 31 December 2026), as given

# PROJECT: REALISTIC PROCEDURAL HUMAN SKIN TEXTURE GENERATION

## 1. PRIMARY OBJECTIVE

Implement a complete procedural human skin texture generation system for the existing human character generator.

The objective is to produce realistic, high-quality skin textures suitable for:
- Human faces.
- Human necks.
- Human torsos.
- Arms.
- Hands.
- Legs.
- Feet.
- Other exposed skin surfaces.

The system must generate convincing human skin with natural pigmentation, anatomical colour variation, pores, fine wrinkles, freckles, moles, subtle imperfections and age-dependent characteristics.

The result must be suitable for a realistic 3D game.

**The skin must look like human skin, not plastic, porcelain, rubber, painted clay, leather or a photograph pasted onto a 3D model.**

The texture system must support procedural character generation, deterministic identity persistence, multiple skin tones, different ages and individual variation.

Do not implement a collection of unrelated random textures.

Implement a coherent skin texture generation pipeline with separate, reusable layers and parameters.

---

# 2. INITIAL TECHNICAL ANALYSIS

Before implementation:

1. Examine the existing character mesh generation system.
2. Examine existing UV mapping.
3. Determine whether face, head, neck and body use separate UV spaces.
4. Examine the current material system.
5. Examine existing texture formats and GPU upload procedures.
6. Examine the skin shader.
7. Identify available texture resolutions.
8. Determine how generated textures are stored and cached.
9. Identify existing texture compression and mipmap systems.
10. Identify how character identity and generation seeds are stored.

The texture system must integrate with the existing renderer.

Do not create an incompatible rendering architecture.

Do not unnecessarily replace existing working material systems.

The target renderer is the existing OpenGL pipeline. Maintain compatibility with the project's supported GLSL version, including OpenGL 3.3 where applicable.

---

# 3. SKIN TEXTURE ARCHITECTURE

Implement skin as a collection of coordinated texture maps.

Do not attempt to represent every skin characteristic in one RGB image.

The minimum texture set must include:

1. Base Color / Albedo.
2. Roughness.
3. Normal.
4. Ambient Occlusion, where appropriate.
5. Subsurface Scattering / Thickness information, where supported.

Additional optional maps:

6. Microdetail Normal.
7. Pigmentation Mask.
8. Freckle Mask.
9. Age Detail Mask.
10. Skin Region Mask.
11. Makeup Mask.
12. Scar and Imperfection Mask.

All maps must use the same UV coordinates and remain correctly aligned.

Implement a material configuration that defines which maps are required and which are optional.

The system must support both:
- Fully generated individual skin textures.
- Shared reusable texture resources with individual variation.

---

# 4. BASE COLOR / ALBEDO TEXTURE

## 4.1 General requirements

Generate a natural human skin base colour.

The albedo texture must represent the actual pigmentation of the skin without baked lighting.

It must not contain:
- Directional shadows.
- Highlights.
- Specular reflections.
- Artificial ambient occlusion.
- Strong photographic lighting gradients.

Lighting belongs to the rendering system, not the albedo texture.

The base colour must remain convincing under different game lighting conditions.

## 4.2 Skin tone generation

Support a broad and continuous range of human skin pigmentation.

The system must support:
- Very light skin.
- Light skin.
- Light-medium skin.
- Medium skin.
- Medium-dark skin.
- Dark skin.
- Very dark skin.

Do not implement skin tones as six rigid colour presets.

Use continuous parameters for:
- Melanin-related pigmentation.
- Warm/cool undertone.
- Redness.
- Yellow/brown pigmentation.
- Regional colour variation.

Avoid oversaturated colours.

Avoid reducing darker skin tones to flat dark brown or black surfaces.

Preserve natural tonal variation and surface detail across the entire range.

## 4.3 Undertones

Support:
- Warm undertones.
- Neutral undertones.
- Cool undertones.
- Olive undertones.

Undertone must influence the overall skin colour naturally.

Do not simply apply a uniform red, yellow or green colour overlay.

## 4.4 Regional pigmentation

Human skin does not have completely uniform pigmentation.

Implement anatomically informed regional colour variation.

FACE:
- Forehead.
- Temples.
- Nose bridge.
- Nose tip.
- Cheeks.
- Chin.
- Upper lip.
- Lower lip.
- Eye region.
- Ears.

BODY:
- Neck.
- Shoulders.
- Chest.
- Abdomen.
- Back.
- Arms.
- Elbows.
- Hands.
- Legs.
- Knees.
- Feet.

Examples:
- Cheeks may have subtle additional redness.
- Nose and ears may have slightly different coloration.
- Lips must have distinct pigmentation.
- Elbows and knees may have slightly different pigmentation.
- Hands may have subtle regional colour differences.

All variations must be subtle.

Avoid obvious painted patches.

---

# 5. FACIAL SKIN MICRODETAIL

This is one of the most important parts of realistic skin generation.

Real human skin has complex microstructure.

Implement several independent detail layers.

## 5.1 Skin pores

Generate realistic pores.

Pores must vary according to anatomical location.

Support:
- Pore size.
- Pore density.
- Pore depth.
- Pore irregularity.
- Regional distribution.

Different facial regions require different pore characteristics.

NOSE:
- More visible pores.
- Higher pore density.
- Greater apparent pore depth.

FOREHEAD:
- Fine pores.
- Relatively regular distribution.

CHEEKS:
- Fine, irregular pores.
- Natural density variation.

CHIN:
- Moderate pore density.
- Slightly different distribution.

EYE REGION:
- Very fine surface detail.
- Smaller apparent pores.

LIPS:
- Do not use ordinary facial pore patterns.
- Use appropriate lip surface structure.

Do not distribute pores uniformly over the entire face.

## 5.2 Pore geometry and appearance

Pores must not look like:
- Black dots.
- Punched holes.
- Repeated circles.
- Gravel.
- Sand.
- Large craters.

Use subtle variations in:
- Shape.
- Orientation.
- Scale.
- Contrast.
- Density.

Pores must be visible primarily at close viewing distances.

They should not make the face look dirty.

## 5.3 Fine skin texture

Implement a subtle microtexture layer.

It should contain:
- Fine irregular surface variation.
- Very small tonal differences.
- Subtle skin grain.
- Fine local roughness variation.

Avoid obvious procedural noise.

Do not use large-scale noise as a replacement for actual skin detail.

---

# 6. SKIN COLOUR VARIATION AND PIGMENTATION

Implement multiple pigmentation layers.

## 6.1 Fine colour variation

Introduce extremely subtle colour variation.

Use multiple low-frequency and medium-frequency procedural patterns.

The result should appear organic rather than algorithmic.

Avoid:
- Repeating patterns.
- Obvious noise.
- Large random blotches.
- Artificial camouflage patterns.
- Marble-like surfaces.

## 6.2 Freckles

Implement an optional freckle generation system.

Parameters:
- Freckle density.
- Freckle size.
- Freckle colour.
- Freckle contrast.
- Freckle clustering.
- Freckle distribution.

Freckles should appear naturally on:
- Nose.
- Upper cheeks.
- Forehead.
- Shoulders.
- Arms.

The system must support characters without freckles.

Freckles must be individually varied and irregular.

Do not create evenly spaced dots.

## 6.3 Moles

Implement individual moles as sparse skin details.

Support:
- Position.
- Size.
- Colour.
- Slight local surface variation.

Moles must be relatively uncommon.

Do not generate excessive numbers of moles.

They must remain consistent with the character's identity.

## 6.4 Hyperpigmentation and minor imperfections

Support subtle:
- Pigmentation variation.
- Small age spots.
- Minor blemishes.
- Old healed marks.
- Small scars.

These details must be optional.

Do not automatically make every NPC look damaged or unhealthy.

---

# 7. ANATOMICALLY DEPENDENT SKIN TEXTURE

The texture generator must understand where on the body a texture is being generated.

A face must not receive the same texture distribution as an arm or abdomen.

Create a region-aware skin generation system.

## 7.1 Face

Generate separate regional characteristics for:
- Forehead.
- Nose.
- Cheeks.
- Eye region.
- Mouth region.
- Chin.
- Temples.
- Ears.

## 7.2 Neck

Support:
- Fine skin detail.
- Natural pigmentation variation.
- Subtle neck folds.
- Age-related creases.

Ensure that the transition from face to neck is seamless.

## 7.3 Hands

Support:
- Fine wrinkles.
- Knuckle pigmentation.
- Subtle veins where appropriate.
- Palm-specific surface characteristics.
- Different characteristics on the back of the hand and palm.

## 7.4 Arms and legs

Support:
- Fine surface detail.
- Subtle pigmentation.
- Elbow and knee characteristics.
- Age-dependent texture changes.
- Optional freckles.

## 7.5 Torso

Support:
- Natural colour variation.
- Fine pores.
- Subtle skin folds.
- Age-related characteristics.
- Region-specific surface properties.

Do not apply facial pore density to the entire body.

---

# 8. AGE-DEPENDENT SKIN GENERATION

Age must affect the actual texture maps.

Do not represent age simply by changing the skin colour or adding a few wrinkle lines.

Create an age-dependent skin parameter system.

## 8.1 Young skin

Characteristics:
- Relatively smooth surface.
- Fine pores.
- Minimal wrinkles.
- Subtle natural colour variation.
- Higher apparent skin elasticity.

Do not make young skin completely smooth or plastic.

## 8.2 Young adult skin

Characteristics:
- Natural pore distribution.
- Subtle skin texture.
- Individual pigmentation.
- Optional freckles.
- Minimal fine lines.

## 8.3 Middle-aged skin

Introduce:
- More visible fine lines.
- Subtle pigmentation irregularities.
- Changes in roughness.
- More visible pores in appropriate regions.
- Early age-related spots.

## 8.4 Elderly skin

Introduce:
- More pronounced wrinkles.
- Age spots.
- Pigmentation variation.
- Fine surface roughness.
- Changes in skin thickness and appearance.
- Increased visible surface irregularity.

Wrinkles must follow anatomical directions.

Do not simply overlay random dark lines.

Age-related geometry changes must also be handled by the head and body generation systems.

The texture generator must complement those changes rather than attempting to simulate everything through colour.

---

# 9. WRINKLE GENERATION

Implement a dedicated wrinkle generation system.

Wrinkles must follow anatomical structures.

Facial regions:

- Forehead horizontal lines.
- Glabellar lines between eyebrows.
- Crow's feet around the outer eyes.
- Lower eyelid lines.
- Nasolabial folds.
- Perioral lines.
- Chin creases.
- Neck folds.

Body regions:

- Neck folds.
- Elbow folds.
- Knuckle creases.
- Palm lines.
- Knee folds.

Wrinkles must vary in:
- Length.
- Depth.
- Width.
- Orientation.
- Density.
- Contrast.

Wrinkles must be integrated into appropriate texture maps.

They should influence normal and roughness maps, not merely appear as dark painted lines.

Do not generate identical wrinkles on every character.

Do not make wrinkles excessively deep unless the character's age and anatomy justify them.

---

# 10. NORMAL MAP GENERATION

Generate a proper tangent-space normal map.

The normal map must represent:
- Fine pores.
- Microtexture.
- Small wrinkles.
- Subtle skin surface irregularities.
- Appropriate regional surface detail.

Normal maps must not contain baked lighting.

Use correct tangent-space conventions for the existing engine.

Ensure that:
- UV seams are handled correctly.
- Mipmaps preserve useful detail.
- Normal directions are correct.
- Compression does not destroy subtle details.

If the renderer supports separate microdetail normals, use them for additional close-up detail.

Avoid excessive normal intensity.

Skin must not look like rough stone.

---

# 11. ROUGHNESS MAP GENERATION

Generate a dedicated roughness map.

Skin roughness must vary naturally.

Support differences between:
- Forehead.
- Nose.
- Cheeks.
- Chin.
- Eyelids.
- Lips.
- Neck.
- Body.

Roughness must be correlated with skin characteristics.

For example:
- Oily areas may have slightly different roughness.
- Dry areas may have different surface response.
- Lips require their own material treatment.
- Fine wrinkles may influence local roughness.

Avoid extreme black-and-white roughness patterns.

The roughness map must remain subtle and believable.

Do not bake specular highlights into this map.

---

# 12. SUBSURFACE / THICKNESS INFORMATION

Where supported by the renderer, generate a map describing relative skin thickness or subsurface contribution.

This map must support realistic light transmission approximations.

Pay attention to:
- Ears.
- Nose.
- Eyelids.
- Cheeks.
- Lips.

The map should represent anatomical differences rather than arbitrary colour variation.

If full subsurface scattering is unavailable, provide a compatible approximation for the existing shader.

Do not confuse the thickness map with the base colour map.

---

# 13. UV MAPPING AND SEAMLESS TEXTURE GENERATION

This is a critical technical requirement.

The skin must not show visible seams between body parts.

## 13.1 UV architecture

Inspect the existing UV system.

Define a consistent texture layout for:
- Head.
- Neck.
- Torso.
- Arms.
- Hands.
- Legs.
- Feet.

Where appropriate, use dedicated UV atlases for the head and body.

The face requires sufficient texture resolution.

Do not waste most of the facial texture area on hidden back-of-head geometry.

## 13.2 UV seam handling

Pay particular attention to:
- Forehead and scalp.
- Face and ears.
- Jaw and neck.
- Neck and torso.
- Shoulder and arm.
- Wrist and hand.
- Hip and leg.

Texture generation must account for UV boundaries.

Use padding and dilation around UV islands.

Generate mipmap-safe edge padding.

Avoid visible colour discontinuities.

## 13.3 Shared anatomical coordinates

Where possible, use anatomical coordinates or shared surface-space masks to generate patterns.

This helps ensure that:
- Freckles follow the character's skin surface.
- Wrinkles follow anatomical directions.
- Regional pigmentation remains correctly positioned.
- The same feature is not duplicated across UV seams.

Do not generate every UV island independently using unrelated random noise.

---

# 14. TEXTURE RESOLUTION AND DETAIL LEVELS

Support multiple texture resolutions.

Recommended starting configurations:

| Texture | Resolution |
|---|---:|
| Face albedo | 2048 × 2048 |
| Face normal | 2048 × 2048 |
| Face roughness | 1024–2048 |
| Body albedo | 2048 × 2048 |
| Body normal | 1024–2048 |
| Body roughness | 1024 |

These are starting targets, not mandatory allocations for every NPC.

Provide configurable quality tiers.

### High quality
For the player and important NPCs.

### Medium quality
For ordinary nearby NPCs.

### Low quality
For distant or less important NPCs.

Use mipmaps and suitable texture compression.

Do not reduce quality by simply deleting all skin detail.

Preserve the most important anatomical colour variation and facial characteristics.

---

# 15. PROCEDURAL TEXTURE GENERATION ALGORITHM

Implement a layered generation pipeline.

Recommended sequence:

STEP 1:
Create the base pigmentation map.

STEP 2:
Apply skin tone and undertone.

STEP 3:
Apply anatomical regional colour masks.

STEP 4:
Generate subtle low-frequency colour variation.

STEP 5:
Generate medium-frequency pigmentation details.

STEP 6:
Generate freckles and optional moles.

STEP 7:
Generate age-dependent characteristics.

STEP 8:
Generate anatomically positioned wrinkles.

STEP 9:
Generate pore distribution.

STEP 10:
Generate microtexture.

STEP 11:
Construct the normal map.

STEP 12:
Construct the roughness map.

STEP 13:
Construct thickness information.

STEP 14:
Apply UV seam padding and dilation.

STEP 15:
Generate mipmaps.

STEP 16:
Validate all texture maps.

STEP 17:
Upload and integrate with the skin material.

All stages must be reproducible using the character's generation seed.

---

# 16. TEXTURE LAYERING SYSTEM

Implement a modular texture composition system.

Recommended logical layers:

LAYER 1 — Base pigmentation.
LAYER 2 — Regional skin colour.
LAYER 3 — Undertone variation.
LAYER 4 — Fine pigmentation variation.
LAYER 5 — Freckles.
LAYER 6 — Moles.
LAYER 7 — Age spots.
LAYER 8 — Wrinkles.
LAYER 9 — Pores.
LAYER 10 — Fine microtexture.
LAYER 11 — Optional scars and blemishes.

Each layer must have:
- Independent intensity.
- Independent seed.
- Enable/disable control.
- Anatomical region mask.
- Appropriate blending method.

The layer system must support non-destructive modification.

Do not bake every layer immediately into one irreversible texture.

Allow the developer to regenerate individual layers without rebuilding everything.

---

# 17. INDIVIDUAL CHARACTER IDENTITY

Every character must have a persistent skin identity configuration.

Store:

- Generation seed.
- Base pigmentation.
- Undertone.
- Regional colour variation.
- Pore configuration.
- Freckle configuration.
- Mole positions.
- Age parameters.
- Wrinkle configuration.
- Microtexture configuration.
- Relevant imperfection settings.

The same configuration must always generate the same skin texture.

Texture regeneration must not randomly change a character's identity.

Support exporting and importing skin configurations.

Support saving generated texture assets where appropriate.

---

# 18. FACE LABORATORY — SKIN TEXTURE INSPECTION

Extend the existing Face Laboratory with a dedicated SKIN TEXTURE LABORATORY.

This must use the actual production texture-generation pipeline.

## 18.1 Main presentation

Display multiple generated skin samples simultaneously.

Include:
- Different skin tones.
- Different undertones.
- Different ages.
- Different pore densities.
- Different freckle patterns.
- Different wrinkle patterns.
- Different skin conditions.

Provide both facial close-ups and larger body-surface samples.

## 18.2 Interactive controls

Provide controls for:

PIGMENTATION:
- Base skin tone.
- Warm/cool undertone.
- Regional redness.
- Pigmentation variation.

MICRODETAIL:
- Pore density.
- Pore size.
- Pore intensity.
- Microtexture intensity.

FEATURES:
- Freckle density.
- Freckle size.
- Mole density.
- Minor imperfections.

AGE:
- Age.
- Fine wrinkle intensity.
- Deep wrinkle intensity.
- Age spot density.

SURFACE:
- Roughness.
- Surface detail.
- Subsurface contribution.

All controls must update the actual generated textures.

## 18.3 Texture map inspection

Provide the ability to display:

- Albedo.
- Normal.
- Roughness.
- Ambient occlusion.
- Thickness.
- Pigmentation mask.
- Freckle mask.
- Age mask.
- Wrinkle mask.

Support switching between individual maps and final material rendering.

## 18.4 Lighting tests

Test the final skin material under:

- Neutral studio lighting.
- Direct daylight.
- Overcast daylight.
- Warm indoor light.
- Cold indoor light.
- Sunset.
- Night lighting.

The skin must remain believable in every configuration.

## 18.5 Texture resolution inspection

Provide:
- Full-resolution view.
- Zoom.
- Mipmap preview.
- UV layout overlay.
- Seam inspection.
- Texture compression comparison.

---

# 19. AUTOMATED QUALITY CONTROL

Implement automatic checks for:

- Missing texture maps.
- Incorrect dimensions.
- Invalid pixel data.
- Incorrect colour-space handling.
- UV seam discontinuities.
- Inconsistent normal directions.
- Excessive texture noise.
- Repeating procedural patterns.
- Incorrect region masks.
- Visible island boundaries.
- Mipmap artefacts.

Create test configurations covering:
- Very light skin.
- Light skin.
- Medium skin.
- Dark skin.
- Very dark skin.
- Young skin.
- Middle-aged skin.
- Elderly skin.

All test configurations must be inspected in the final production shader.

A texture that looks good as a standalone image but fails on the actual character mesh must be considered a failed test.

---

# 20. PERFORMANCE AND MEMORY MANAGEMENT

The system must support large NPC populations.

Do not generate all textures from scratch every time a character is instantiated.

Implement:

- Deterministic texture caching.
- Shared reusable texture layers.
- Texture atlases where appropriate.
- Efficient texture composition.
- GPU upload batching.
- Asynchronous generation where appropriate.
- Memory-aware texture allocation.
- Proper resource cleanup.

Cache keys must account for all parameters that materially affect the generated result.

Do not reuse an incompatible texture simply because two characters have similar skin tones.

Preserve individual details such as freckles and moles.

Provide configurable texture quality based on character importance and viewing distance.

---

# 21. ARTISTIC QUALITY REQUIREMENTS

The target appearance is realistic human skin suitable for a modern 3D game.

The skin must have:

- Natural pigmentation.
- Subtle colour variation.
- Anatomically correct regional characteristics.
- Fine pores.
- Appropriate surface roughness.
- Natural imperfections.
- Age-appropriate detail.
- Convincing response to lighting.

Avoid:
- Plastic appearance.
- Wax appearance.
- Porcelain appearance.
- Leather-like surfaces.
- Stone-like normal maps.
- Excessive procedural noise.
- Repeating patterns.
- Excessive freckles.
- Artificial red patches.
- Oversized pores.
- Dark painted wrinkles.
- Uniform skin colour.

Do not make every character look airbrushed.

Do not make every character look damaged.

The system must generate ordinary healthy human skin with natural individual variation.

---

# 22. DEVELOPMENT ORDER

Implement in this order:

PHASE 1 — Analyse UVs and existing skin materials.

PHASE 2 — Implement base pigmentation generation.

PHASE 3 — Implement skin tone and undertone system.

PHASE 4 — Implement anatomical regional colour variation.

PHASE 5 — Implement pores and microtexture.

PHASE 6 — Implement freckles, moles and minor imperfections.

PHASE 7 — Implement age-dependent details.

PHASE 8 — Implement wrinkles.

PHASE 9 — Implement normal maps.

PHASE 10 — Implement roughness maps.

PHASE 11 — Implement thickness and subsurface information.

PHASE 12 — Implement seamless UV handling.

PHASE 13 — Implement deterministic identity storage.

PHASE 14 — Integrate with the production skin shader.

PHASE 15 — Extend Face Laboratory.

PHASE 16 — Implement automated quality tests.

PHASE 17 — Optimise texture generation and memory use.

Do not skip phases.

Do not implement random detail generation before the base pigmentation and UV system work correctly.

---

# 23. FINAL ACCEPTANCE REQUIREMENTS

The implementation is complete only when:

1. Skin texture generation is fully procedural.
2. The system produces multiple natural skin tones.
3. Undertones are supported.
4. Regional pigmentation is anatomically appropriate.
5. Pores are realistic and region-dependent.
6. Freckles and moles are optional and deterministic.
7. Age influences actual texture characteristics.
8. Wrinkles follow anatomical directions.
9. Normal maps are correctly generated.
10. Roughness maps are correctly generated.
11. UV seams are not visibly disruptive.
12. Face and body textures integrate correctly.
13. Texture identity is persistent.
14. The material works under different lighting conditions.
15. Texture generation is efficient enough for the intended NPC population.
16. The Face Laboratory supports detailed texture inspection.
17. All texture maps work in the actual game renderer.

Provide:
- Modified source files.
- Texture generation architecture.
- Texture parameter documentation.
- Skin material documentation.
- Example generated texture sets.
- Performance measurements.
- Automated test results.
- Known limitations.

# FINAL INSTRUCTION

Do not confuse realistic skin with adding more noise, more pores, more wrinkles or more colour variation.

Human skin is subtle.

The most important qualities are:
1. Correct pigmentation.
2. Anatomically appropriate colour variation.
3. Fine, irregular surface detail.
4. Correct roughness.
5. Convincing light interaction.
6. Consistency across the entire character.

A close-up face must look like human skin.

A distant character must still look like a person rather than a textured mannequin.

**Generate believable skin first. Add imperfections second. Never use excessive detail to hide incorrect skin rendering.**
