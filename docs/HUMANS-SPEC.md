# The specification for the people, as it was given

*The text as received breaks off in Part 4.1; what follows after it is not known here yet.*

MASTER DEVELOPMENT SPECIFICATION
PROCEDURAL HUMAN BODY GENERATION, ANATOMY, SKELETON, AND REALISTIC MOVEMENT SYSTEM
PROJECT CONTEXT
Implement a complete procedural human generation and animation system for an existing C++ / OpenGL game engine.
The system is intended for an open-world, photorealistic fantasy environment inspired by Ukrainian rural life around 1900–1920, existing in an extraordinarily advanced technological civilization.
The game contains:

* Men, women, elderly people, teenagers, and children.
* Farmers, gardeners, shepherds, fishermen, blacksmiths, traders, priests, and travelers.
* People working alongside sophisticated agricultural robots.
* People walking along rural roads, fields, forests, riverbanks, village streets, and seashores.
* People performing everyday activities in villages, markets, cottages, workshops, and farms.

The characters must look like real human beings.
Their anatomy, body proportions, facial features, movement, balance, gait, and interactions must be convincing.
This is a production system, not an isolated demonstration.
PART 1 — DEVELOPMENT PRINCIPLES
1.1 Fundamental requirements
Develop a modular procedural human system with the following capabilities:

1. Generate a complete human body from parameters.
2. Generate individual facial identities.
3. Generate realistic anatomical proportions.
4. Generate male and female body types.
5. Generate different ages and age-related anatomical characteristics.
6. Generate clothing that fits the underlying body.
7. Generate a consistent humanoid skeleton.
8. Generate skinning weights and deformation data.
9. Animate characters through procedural motion systems.
10. Support realistic walking, running, standing, turning, sitting, bending, and working.
11. Support terrain-aware movement.
12. Support interaction with objects and other characters.
13. Support procedural animation of hands, fingers, head, shoulders, and facial expressions.
14. Support distance-based animation and rendering LOD.
15. Support deterministic character generation.
16. Support saving and restoring character identities and states.

Do not implement these as disconnected features.
They must operate as one integrated character pipeline.
1.2 Mandatory engineering rules
Before implementing anything:

* Inspect the existing project architecture.
* Identify the existing rendering system.
* Identify mesh, material, shader, and asset management systems.
* Identify the physics engine and character collision implementation.
* Identify existing NPC logic and navigation.
* Identify world streaming and entity lifecycle management.
* Identify the existing animation infrastructure, if any.
* Identify the save/load architecture.

Reuse existing systems wherever possible.
Do not create a second independent physics engine, renderer, entity manager, or world simulation.
Do not replace working project systems merely to simplify implementation.
Do not introduce unnecessary external dependencies.
If an existing system lacks a required capability, extend it through a clearly separated module.
Use C++ and the existing OpenGL rendering architecture.
1.3 Performance requirements
This is an open-world environment with potentially many visible inhabitants.
The system must not:

* Rebuild the complete human mesh every frame.
* Recalculate all skinning weights every frame.
* Simulate every finger physically at all times.
* Create hundreds of independent physics objects per character.
* Run full-body IK for every distant NPC.
* Run full facial animation for every visible NPC.
* Keep every character at maximum detail outside the visible area.
* Allocate and destroy large amounts of memory during ordinary animation.

Use reusable geometry, cached data, deterministic procedural generation, animation LOD, and distance-based simulation.
Use the existing world streaming system.
Characters must preserve their identity and important state when unloaded and subsequently regenerated.
PART 2 — PROCEDURAL HUMAN BODY GENERATION
2.1 Overall generation architecture
Implement the human generator as a parametric anatomical system.
A character should be generated from a structured parameter set rather than assembled randomly from unrelated body parts.
The generation pipeline should be:

1. Select biological and visual character parameters.
2. Generate a base anatomical body.
3. Apply body proportions.
4. Apply anatomical variation.
5. Generate head and facial geometry.
6. Generate hands and feet.
7. Generate anatomical details.
8. Generate the skeleton.
9. Generate skinning weights.
10. Generate clothing fitted to the body.
11. Generate materials and textures.
12. Register the finished character in the game.

The system should support two methods:
Method A — Parametric base topology
Use reusable anatomically constructed base meshes with controlled vertex deformation.
Method B — Procedural surface construction
Use procedural surfaces for selected body parts and details where appropriate.
Prefer Method A for the principal human anatomy because it provides more reliable topology, deformation, and skinning.
Do not generate humans by attaching independent primitive shapes together.
A human should have coherent anatomy and continuous visible surfaces.
2.2 Character parameter structure
Create a HumanGenerationProfile.
It should contain at least:
Identity

* Unique character ID.
* Generation seed.
* Character archetype.
* Sex-specific anatomical profile.
* Age.
* Height.
* Body mass.
* Body build.
* Individual identity parameters.

Body

* Shoulder width.
* Chest width.
* Chest depth.
* Ribcage proportions.
* Waist circumference.
* Hip width.
* Pelvis proportions.
* Torso length.
* Neck length.
* Arm length.
* Forearm length.
* Hand size.
* Leg length.
* Thigh proportions.
* Calf proportions.
* Foot length.
* Foot width.

Appearance

* Skin tone.
* Skin variation.
* Hair color.
* Hair density.
* Eye color.
* Facial hair.
* Facial structure.
* Scars and imperfections.
* Age-related features.

Clothing

* Garment selection.
* Garment size.
* Garment fit.
* Fabric type.
* Color palette.
* Embroidery pattern.
* Wear level.
* Dirt level.
* Seasonal clothing configuration.

All parameters must be validated and clamped to anatomically reasonable ranges.
Use deterministic random generation from the character seed.
The same character ID and generation parameters must always produce the same person.
2.3 Human anatomical proportions
Implement a proportion system based on anatomical landmarks.
Do not simply scale the entire body uniformly.
Different body regions must have independent but correlated dimensions.
Establish a consistent body measurement convention.
Use head height as a convenient reference unit.
A normal adult character should generally fall within approximately 7–8 head heights, with variation according to sex, age, and individual stature.
Create separate proportion profiles for:

* Adult male.
* Adult female.
* Elderly male.
* Elderly female.
* Adolescent.
* Child.

Do not apply adult proportions to children.
Children must have developmentally appropriate proportions:

* Relatively larger heads.
* Shorter limbs relative to the torso.
* Different shoulder-to-hip relationships.
* Age-appropriate facial proportions.

Elderly characters must not simply be shorter versions of adults.
Include:

* Changes in posture.
* Reduced spinal extension.
* Slightly different joint alignment.
* Age-related skin and facial changes.
* Individual variations in body mass and muscle volume.

Do not make every elderly person stooped or frail.
2.4 Anatomical body regions
Create independently controllable anatomical regions with coherent connections.
Head and neck

* Cranium.
* Forehead.
* Brow ridge.
* Cheeks.
* Jaw.
* Chin.
* Nose.
* Ears.
* Mouth.
* Neck.
* Jaw-to-neck transition.

Torso

* Ribcage.
* Pectoral region.
* Abdomen.
* Waist.
* Lower back.
* Upper back.
* Shoulder girdle.
* Pelvis.
* Gluteal region.

Arms

* Shoulder.
* Upper arm.
* Elbow.
* Forearm.
* Wrist.
* Palm.
* Thumb.
* Four fingers.

Legs

* Hip.
* Thigh.
* Knee.
* Patella region.
* Calf.
* Ankle.
* Heel.
* Foot.
* Toes.

Each region must be anatomically recognizable without creating visible seams.
Use proper anatomical transitions between regions.
Avoid the appearance of disconnected mannequin parts.
2.5 Muscle and soft-tissue definition
The body must have believable volumes.
Create a layered anatomical volume system.
Important muscle groups:
Upper body

* Deltoids.
* Pectorals.
* Trapezius.
* Latissimus dorsi.
* Biceps.
* Triceps.
* Forearm flexors and extensors.

Core

* Abdominal muscles.
* Obliques.
* Lower-back muscles.

Lower body

* Gluteal muscles.
* Quadriceps.
* Hamstrings.
* Gastrocnemius.
* Soleus.
* Tibialis anterior.

Do not model bodybuilders by default.
Most village inhabitants should have ordinary physiques.
Farmers may have stronger shoulders, backs, forearms, and legs from physical work.
Older people may have reduced muscle volume.
Young adults may have different muscle definition depending on occupation and lifestyle.
The system must distinguish:

* Bone structure.
* Muscle volume.
* Subcutaneous fat.
* Skin surface.

Use anatomically plausible volume transitions.
Avoid excessive visible muscle definition under ordinary clothing.
2.6 Skin surface
Create a realistic skin material system.
Support:

* Base skin color.
* Subtle color variation.
* Roughness variation.
* Fine normal detail.
* Pores.
* Subtle wrinkles.
* Age spots.
* Freckles.
* Minor scars.
* Natural color variation around joints and facial regions.

Where supported by the renderer, implement subsurface scattering or an efficient approximation.
Skin must not look like plastic, polished rubber, wax, or porcelain.
Do not use excessive gloss.
Provide appropriate material variation between:

* Face.
* Hands.
* Arms.
* Legs.
* Older skin.
* Younger skin.

PART 3 — PROCEDURAL HEAD AND FACE GENERATION
3.1 Facial identity system
The face is one of the most important components of NPC individuality.
Do not generate every character by changing only hair and skin color.
Create an independent facial identity parameter system.
Parameters should include:

* Overall head width.
* Head height.
* Forehead height.
* Forehead slope.
* Cheekbone prominence.
* Cheek volume.
* Jaw width.
* Jaw angle.
* Chin length.
* Chin width.
* Nose bridge height.
* Nose bridge width.
* Nose length.
* Nose tip shape.
* Nostril width.
* Eye spacing.
* Eye depth.
* Eye size.
* Eyebrow thickness.
* Eyebrow position.
* Mouth width.
* Upper lip thickness.
* Lower lip thickness.
* Ear size.
* Ear angle.

Use correlated parameters to prevent anatomically implausible combinations.
3.2 Facial variation
Create a library of base facial structures.
For example:

* Narrow face.
* Broad face.
* Rounded face.
* Long face.
* Angular face.
* Soft facial structure.
* Prominent cheekbones.
* Strong jaw.
* Narrow jaw.

The procedural system should blend these base structures through controlled morph targets or equivalent mesh deformation.
Do not simply interpolate every vertex independently without regard to anatomical relationships.
Facial features must remain attached correctly to the head surface.
The same face must remain consistent across every animation state.
3.3 Eyes
Implement realistic eyes.
Each eye should contain:

* Eyeball geometry.
* Iris.
* Pupil.
* Sclera.
* Eyelids.
* Tear line.
* Eye socket.
* Eyebrows.

Support:

* Independent eye movement.
* Blinking.
* Looking at objects.
* Looking at other characters.
* Looking toward the direction of movement.
* Subtle eye movements.

Avoid exaggerated cartoon eyes.
Eye placement must remain consistent with the facial structure.
3.4 Mouth and jaw
Implement:

* Upper and lower lips.
* Mouth opening.
* Jaw movement.
* Cheek movement.
* Smile deformation.
* Frown deformation.
* Speech-related mouth shapes.

Provide a compact facial animation system that supports:

* Neutral.
* Smile.
* Frown.
* Surprise.
* Concentration.
* Concern.
* Curiosity.
* Tiredness.
* Speech.

Facial expressions must be subtle and appropriate for ordinary rural life.
3.5 Hair and facial hair
Create a procedural hairstyle system.
Support:

* Short hair.
* Medium hair.
* Long hair.
* Tied hair.
* Braids.
* Traditional head coverings.
* Mustaches.
* Short beards.
* Long beards.
* Sideburns.

Use appropriate techniques such as hair cards, instanced strands, or simplified mesh-based hairstyles.
Select the technique based on distance and rendering budget.
Hair must not look like a solid plastic helmet.
Support natural variation in:

* Hairline.
* Density.
* Direction.
* Length.
* Color.
* Grayness.
* Individual hairstyle silhouette.

Headscarves, caps, and other traditional headwear must fit the head correctly.
PART 4 — PROCEDURAL HANDS AND FEET
4.1 Hands
Hands are essential for believable characters.
Do not use simple
