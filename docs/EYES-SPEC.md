# Eye specification (from the user, 31 December 2026), as given

TECHNICAL IMPLEMENTATION SPECIFICATION
REALISTIC HUMAN EYES AND ORBITAL ANATOMY
Procedural Human Character Generation System
1. PRIMARY OBJECTIVE
Implement a highly realistic procedural human eye and eye-socket generation system.
The objective is to create anatomically convincing human eyes that are naturally integrated into the skull and surrounding facial geometry.
The eyes must look like actual human eyes embedded in an actual human head.
They must not resemble:

* Glass marbles.
* Plastic doll eyes.
* Two spheres attached to a face.
* Cartoon eyes.
* Flat textures painted onto the head.
* Floating eyeballs.
* Oversized artificial eyes.
* Eyes surrounded by unnaturally dark holes.

The complete eye region must include:

1. Anatomical orbital cavity.
2. Orbital rim.
3. Brow ridge.
4. Orbital fat and soft tissue.
5. Eyeball.
6. Sclera.
7. Cornea.
8. Iris.
9. Pupil.
10. Upper eyelid.
11. Lower eyelid.
12. Eyelid margins.
13. Inner and outer canthi.
14. Tear duct region.
15. Eyelid folds.
16. Eyelashes.
17. Eyebrows.
18. Surrounding skin and facial transitions.

All components must work together as one coherent anatomical system.
The most important principle: the eye is not simply an object placed inside the head. The surrounding face must be constructed around the eyeball and orbital anatomy.
2. UNDERSTAND THE ORBITAL ANATOMY
Before constructing geometry, establish a coherent anatomical model of the human orbital region.
The orbital cavity is a three-dimensional structure formed by the bones of the skull.
It is not a simple circular hole.
It is a roughly pyramidal cavity with an opening facing forward and slightly outward.
The eye sits inside this cavity, surrounded by soft tissues.
2.1 Orbital bones and landmarks
Represent the following structures in the underlying head geometry:

* Frontal bone.
* Supraorbital margin.
* Superciliary arch.
* Zygomatic bone.
* Medial orbital wall.
* Lateral orbital wall.
* Infraorbital margin.
* Nasal root region.

The visible eye socket must be shaped by these structures.
The upper orbital rim is associated with the brow ridge.
The lateral orbital rim transitions toward the cheekbone.
The lower orbital rim transitions into the upper cheek.
The medial orbital region transitions toward the nose.
These transitions must be smooth and anatomically coherent.
2.2 Orbital cavity shape
The orbital cavity must have:

* A defined depth.
* A natural forward-facing opening.
* A wider anterior opening.
* A narrowing posterior region.
* Appropriate medial and lateral boundaries.

Do not create a cylindrical hole in the head.
Do not create two circular indentations.
The socket must follow the actual anatomical shape of the orbit.
2.3 Orbital soft tissue
The eyeball is surrounded by orbital fat and connective tissues.
Represent this volume using the surrounding head geometry and appropriate soft-tissue volumes.
The eyeball must not appear suspended in an empty cavity.
The surrounding tissue must produce natural transitions between:

* Eyeball.
* Eyelids.
* Orbital rim.
* Brow.
* Cheeks.
* Nose bridge.

Avoid excessive dark ambient occlusion around the eyes.
The socket should look deep enough to contain the eye without looking like a skull hole.
3. EYEBALL GEOMETRY
3.1 General proportions
Create a realistic human eyeball with an approximately spherical overall shape.
Use a starting adult eyeball diameter of approximately 24 mm.
The eyeball must be positioned inside the orbital cavity.
It must be partially concealed by the eyelids.
It must not protrude excessively from the face.
The visible portion of the eye should be determined by the eyelid opening, not by flattening or scaling the eyeball arbitrarily.
Maintain consistent anatomical scale relative to the head.
Do not independently randomise the size of the left and right eyeballs beyond subtle natural variation.
3.2 Eyeball positioning
Position the eyeball using anatomical landmarks.
Important parameters:

* Horizontal position.
* Vertical position.
* Depth inside the orbit.
* Rotation.
* Distance between the eyes.
* Orientation relative to the skull.

The eyeballs should normally be approximately symmetrical.
The eyes must point in compatible directions.
Do not place the eyeballs too far forward.
Do not recess them so deeply that the eyelids and surrounding skin appear unnaturally hollow.
3.3 Eyeball surface
The eyeball must have separate material regions:

* Sclera.
* Cornea.
* Iris.
* Pupil.

Do not use a single flat texture to simulate all four.
The cornea must have its own geometry or an appropriately implemented optical surface.
The iris must sit behind the cornea.
The pupil must be part of the iris system.
The sclera must remain visible around the iris according to the eyelid opening and gaze direction.
4. SCLERA
The sclera is the white outer part of the eye.
It must not be pure white.
Use a slightly warm, natural off-white base colour.
Include very subtle variations in colour.
Avoid:

* Completely white glowing eyeballs.
* Excessive red veins.
* Grey or dirty-looking sclera.
* Strong yellow coloration.
* Uniform plastic reflections.

The sclera must have a natural wet surface appearance.
Use a controlled specular response.
The sclera must remain integrated with the cornea and surrounding eye geometry.
Do not expose excessive sclera above or below the iris in a neutral expression.
5. CORNEA AND OPTICAL STRUCTURE
5.1 Corneal geometry
Implement a transparent, convex corneal surface over the iris and pupil.
The cornea must be:

* Slightly protruding.
* Smooth.
* Transparent.
* Optically coherent.
* Properly integrated with the eyeball.

Do not use an excessively large transparent sphere around the entire eye.
The cornea must not create a visible spherical bubble.
5.2 Reflections
The cornea must produce realistic reflections of the environment.
Use the rendering system's existing reflection and specular capabilities.
Reflections should be subtle and physically plausible.
Avoid:

* Large artificial white circles.
* Multiple unrelated bright spots.
* Excessive glossy reflections.
* A permanently visible studio-light reflection that does not correspond to the scene.

The eye must respond to actual game lighting.
5.3 Moisture
Add a subtle wet appearance.
The eye should look moist, not oily.
The transition between cornea and sclera must not produce an obvious artificial seam.
6. IRIS
The iris is one of the most visually important elements.
It must look like a three-dimensional anatomical structure, not a flat coloured disc.
6.1 Geometry
Create a slightly recessed iris surface behind the cornea.
Support:

* Different iris diameters.
* Different iris colours.
* Natural iris patterns.
* Darker outer limbal ring.
* Radial fibre-like structures.

Use a realistic iris geometry or texture with appropriate depth.
6.2 Colour variations
Support:

* Brown.
* Dark brown.
* Hazel.
* Green.
* Blue.
* Grey.
* Amber.

Allow natural colour variations within each category.
Avoid excessively saturated fantasy colours in ordinary human characters.
6.3 Iris details
Use subtle radial patterns.
The iris must have:

* Natural radial fibres.
* Irregular pigmentation.
* A darker outer boundary.
* A darker region around the pupil.

Do not generate perfectly symmetrical decorative patterns.
Do not use obvious repeated radial textures.
6.4 Iris positioning
The iris must remain correctly positioned relative to the pupil.
When the eye rotates, the iris and pupil must move together.
Do not animate the iris independently of the eyeball unless implementing a deliberate specialised effect.
7. PUPIL
The pupil is a dark opening in the iris.
Implement it as a distinct optical feature.
Requirements:

* Approximately circular under ordinary viewing conditions.
* Centrally positioned in the iris.
* Correctly aligned with the gaze direction.
* Able to change size.

Implement pupil dilation and contraction.
Support:

* Normal daylight pupil size.
* Low-light dilation.
* Bright-light contraction.
* Subtle emotional or physiological variations where appropriate.

Avoid:

* Completely flat black painted circles.
* Irregular pupil shapes in ordinary human characters.
* Excessively large pupils.
* Unnaturally small pupils.

Pupil size must be controlled independently of iris size.
8. EYELID GEOMETRY — CRITICAL PRIORITY
This is the most important part of the entire implementation.
Many procedural human models fail because the eyeball is correct but the eyelids are badly constructed.
The eyelids must be actual three-dimensional anatomical geometry.
They must wrap around the eyeball.
They must connect seamlessly to the surrounding facial skin.
8.1 Upper eyelid
Create an anatomically shaped upper eyelid.
It must:

* Follow the curvature of the eyeball.
* Cover a portion of the upper sclera.
* Form a natural upper eyelid margin.
* Transition into the upper eyelid fold.
* Connect to the inner and outer eye corners.
* Blend into the surrounding skin.

The upper eyelid must have thickness.
Do not represent it as a thin flat strip.
Do not draw an artificial dark line across the eye.
The upper eyelid should normally cover part of the upper iris.
Its curvature must be natural and variable.
8.2 Lower eyelid
Create a separate but integrated lower eyelid structure.
It must:

* Follow the lower curvature of the eyeball.
* Have a natural eyelid margin.
* Transition into the infraorbital region.
* Connect correctly to the inner and outer canthi.
* Maintain appropriate contact with the eyeball.

The lower eyelid must not look like a painted line.
Avoid excessive dark circles.
Avoid sharp transitions between the lower eyelid and cheek.
8.3 Eyelid thickness
The eyelids must have visible anatomical thickness.
The thickness should be subtle and appropriate to the character.
Avoid:

* Paper-thin eyelids.
* Thick rubber-like eyelids.
* Excessively dark borders.
* Sharp geometric edges.

The eyelid margins must follow the eyeball surface.
8.4 Eyelid opening
Implement a variable eye opening.
Parameters:

* Upper lid height.
* Lower lid height.
* Eye aperture width.
* Eye aperture height.
* Inner corner position.
* Outer corner position.
* Eye inclination.

These parameters must be coordinated.
Do not generate extremely wide eye openings by simply raising the upper eyelid.
The surrounding brow and orbital structure must remain coherent.
9. INNER AND OUTER EYE CORNERS
9.1 Medial canthus
The inner corner of the eye must have a convincing anatomical structure.
Include:

* Medial eyelid junction.
* Tear caruncle.
* Lacrimal region.
* Natural skin transition toward the nose.

The tear caruncle should be subtle.
Do not create a large red object in the inner corner.
9.2 Lateral canthus
The outer eye corner must connect the upper and lower eyelids naturally.
The eyelids must converge into the surrounding skin.
Avoid a sharp triangular gap.
Avoid eyelids that appear disconnected from the head.
9.3 Canthal inclination
Support natural variations in eye inclination.
Possible variations:

* Neutral.
* Slightly upward.
* Slightly downward.

Keep variations within plausible human ranges.
Do not exaggerate the angle into an anime-style appearance.
10. EYELID FOLDS AND SURROUNDING TISSUE
Implement natural eyelid folds.
Support variations in:

* Upper eyelid crease.
* Visible upper lid fold.
* Lower eyelid crease.
* Inner eye fold.
* Eyelid fullness.
* Upper orbital fat volume.

The eyelid fold must follow the underlying anatomy.
Do not create a separate floating strip above the eye.
Support variation in the appearance of the upper eyelid, including different degrees of visible crease and upper lid fullness.
The surrounding tissue must transition naturally into the brow and cheek.
10.1 Under-eye region
Create a natural lower orbital transition.
Include:

* Lower eyelid.
* Infraorbital soft tissue.
* Subtle tear trough.
* Upper cheek transition.

Avoid:

* Permanent black eye bags.
* Excessively deep dark circles.
* Completely flat under-eye surfaces.
* Sharp horizontal grooves.

Age may influence the prominence of these structures.
11. EYEBROW RIDGE AND BROW STRUCTURE
The eyebrow region must be constructed as part of the skull and facial surface.
It must not be a separate decorative object.
11.1 Brow ridge
The supraorbital region must have natural volume.
Support:

* More pronounced brow ridge.
* Less pronounced brow ridge.
* Different forehead-to-brow transitions.

The brow ridge must influence the shadow and depth of the eye socket.
Avoid exaggerated protruding ridges.
11.2 Eyebrow position
Eyebrows must follow the natural shape of the brow region.
Support:

* Height.
* Thickness.
* Length.
* Arch.
* Density.
* Individual hair direction.

Eyebrows must not be completely straight black strips.
11.3 Eyebrow geometry
Use hair cards, curves, strands or another suitable technique.
Eyebrow geometry must:

* Follow the skin surface.
* Have natural density.
* Have varying hair lengths.
* Follow plausible growth directions.
* Avoid visible gaps.

Eyebrows must not intersect the eyelids during expressions.
12. EYE SHAPE VARIATION
Create meaningful human eye variation.
Do not generate all NPCs with identical eyes.
Support variations in:
Eye aperture

* Narrow.
* Average.
* Wide.

Eye inclination

* Neutral.
* Slight upward inclination.
* Slight downward inclination.

Eye depth

* Deep-set.
* Average.
* Slightly prominent.

Eyelid structure

* More visible upper crease.
* Less visible upper crease.
* Fuller upper lid.
* Thin upper lid.
* Fuller lower lid.

Eye shape

* Almond-shaped.
* More rounded.
* Narrower.
* Broader.

Eye spacing

* Slightly closer.
* Average.
* Slightly wider.

All combinations must remain anatomically plausible.
Do not use stereotypes or exaggerated ethnic caricatures.
Eye shape variation must emerge from coordinated geometry and tissue structure.
13. EYE GAZE AND MOVEMENT
Implement realistic eye movement.
13.1 Independent eyeball rotation
Each eyeball must support:

* Horizontal rotation.
* Vertical rotation.
* Small rotational adjustments.

The movement must be constrained by realistic anatomical limits.
13.2 Coordinated gaze
Both eyes must normally converge on the same target.
Implement a shared gaze target.
Calculate the required rotation for each eye based on its position.
Prevent:

* Crossed eyes.
* Divergent eyes.
* Different gaze directions.
* Excessive eye rotation.
* Iris displacement unrelated to eyeball movement.

13.3 Eye movement hierarchy
Use the following hierarchy:
HEAD ROTATION
↓
EYE TARGET
↓
LEFT AND RIGHT EYEBALL ROTATION
↓
CORNEA / IRIS / PUPIL
↓
EYELID ADJUSTMENT
The eyelids should respond subtly to the eye's orientation.
For example, looking upward or downward should change the visible portion of the sclera and iris naturally.
13.4 Eye movement behaviour
Implement:

* Smooth gaze transitions.
* Occasional small gaze adjustments.
* Blinking.
* Eye contact.
* Looking toward sounds or nearby events.
* Natural gaze shifts during conversation.

Avoid robotic constant tracking.
14. BLINKING SYSTEM
Implement anatomically convincing blinking.
A blink is primarily an upper eyelid movement with coordinated lower eyelid participation.
Do not simply scale the eyeball or apply a black texture over the eye.
14.1 Blink animation
During blinking:

1. The upper eyelid moves downward.
2. The lower eyelid moves slightly upward.
3. The eyelid margins meet.
4. The eye remains closed briefly.
5. The eyelids reopen smoothly.

The movement must follow the eyeball curvature.
14.2 Blink timing
Use natural variation in:

* Blink interval.
* Blink duration.
* Blink strength.

Support:

* Normal blink.
* Slow blink.
* Brief double blink.
* Deliberate blink.
* Blink during speech.

Avoid synchronised robotic blinking across all NPCs.
14.3 Blink integrity
During a closed-eye state:

* No eyeball should be visible through the eyelids.
* No geometry gaps should appear.
* Eyelids must not intersect excessively.
* Eyelashes must not penetrate the eyeball.

15. EYELASHES
Implement realistic eyelashes.
Eyelashes should be subtle.
Support:

* Upper eyelashes.
* Lower eyelashes.
* Different density.
* Different length.
* Natural curvature.

Upper eyelashes should generally be more visible than lower eyelashes.
Do not create thick black geometric borders.
Avoid exaggerated artificial eyelashes unless the character is explicitly wearing makeup.
Eyelashes must follow the eyelid margins and deform with blinking.
Use an efficient rendering technique suitable for the engine.
16. FACIAL ANIMATION INTEGRATION
The eye system must integrate with the global facial morph-target architecture.
Required controls:
EYE POSITION:

* Look left.
* Look right.
* Look up.
* Look down.
* Look toward target.

EYELIDS:

* Blink left.
* Blink right.
* Blink both.
* Squint left.
* Squint right.
* Widen left.
* Widen right.

EYEBROWS:

* Raise left.
* Raise right.
* Lower left.
* Lower right.
* Inner brow raise.
* Brow compression.

Additional combined expressions:

* Surprise.
* Suspicion.
* Anger.
* Sadness.
* Concentration.
* Fatigue.
* Friendly expression.

All movements must be compatible with different identity morph configurations.
A character with narrow eyes must still blink correctly.
A character with deep-set eyes must still look in different directions naturally.
A character with different eyelid structures must retain its identity during animation.
17. AGE-DEPENDENT EYE ANATOMY
The eye region must change naturally with age.
Young characters

* Relatively smooth eyelid skin.
* Full orbital soft tissue.
* Less pronounced wrinkles.
* Age-appropriate eye proportions.

Middle-aged characters

* Subtle upper eyelid folds.
* More visible lower eyelid structure.
* Fine wrinkles.
* Slight changes in orbital fat distribution.

Elderly characters

* More pronounced eyelid folds.
* Reduced orbital fullness in some individuals.
* Fine and deeper wrinkles.
* Possible upper eyelid drooping.
* Changes in under-eye tissue.

Do not make every elderly character look identical.
Age must influence both geometry and skin material.
18. EYE MATERIALS AND LIGHTING
Create dedicated materials for:

* Sclera.
* Cornea.
* Iris.
* Pupil.
* Eyelid skin.
* Eyelashes.
* Eyebrow hair.

The materials must work with the existing game rendering pipeline.
Avoid:

* Glowing eyes.
* Excessively reflective eyeballs.
* Artificial white sclera.
* Flat iris textures.
* Opaque corneas.
* Unnatural black borders.

Test the eyes under:

* Bright daylight.
* Overcast daylight.
* Warm indoor lighting.
* Cold indoor lighting.
* Side lighting.
* Front lighting.
* Low-light conditions.

The eye must remain recognisably human in every condition.
19. PROCEDURAL EYE GENERATION
Implement deterministic eye generation.
Each character must have a persistent eye identity configuration.
Include:

* Eye spacing.
* Eye size.
* Eye depth.
* Eye inclination.
* Eye aperture.
* Eyelid configuration.
* Brow ridge configuration.
* Iris colour.
* Iris pattern seed.
* Pupil configuration.
* Eye asymmetry.

The parameters must be anatomically constrained.
Generate left and right eyes from a shared base configuration, then introduce subtle controlled asymmetry.
Never independently randomise every eye parameter.
The resulting eyes must look like a coherent pair belonging to the same person.
20. FACE LABORATORY — EYE TESTING MODULE
Extend the previously specified Face Laboratory with a dedicated EYE INSPECTION MODE.
This module is mandatory.
20.1 Eye comparison grid
Display at least 24 different eye configurations simultaneously.
Use identical lighting and camera settings.
Show:

* Front view.
* Three-quarter view.
* Close-up view.

The purpose is to evaluate whether the generator produces natural and diverse eyes.
20.2 Eye parameter panel
Add controls for:
ORBIT:

* Socket depth.
* Orbital width.
* Brow ridge prominence.
* Orbital opening.

EYEBALL:

* Size.
* Position.
* Depth.
* Rotation.

EYE SHAPE:

* Aperture width.
* Aperture height.
* Inclination.
* Eye curvature.

EYELIDS:

* Upper lid height.
* Lower lid height.
* Upper lid fullness.
* Lower lid fullness.
* Crease depth.
* Eyelid thickness.

IRIS:

* Colour.
* Diameter.
* Pattern.
* Outer ring intensity.

PUPIL:

* Size.
* Dilation.

EYEBROWS:

* Height.
* Arch.
* Thickness.
* Density.

ASYMMETRY:

* Eye position asymmetry.
* Eyelid asymmetry.
* Brow asymmetry.

All parameters must update the actual procedural model immediately.
20.3 Eye animation test
Add a dedicated animation panel with:

* Blink.
* Slow blink.
* Double blink.
* Look left.
* Look right.
* Look up.
* Look down.
* Follow target.
* Squint.
* Wide-eyed expression.

Allow manual control and automatic playback.
20.4 Eye diagnostic views
Provide:

* Normal shaded view.
* Wireframe.
* Eyeball-only view.
* Orbital geometry view.
* Eyelid-only view.
* Iris and pupil view.
* Material diagnostic view.
* Deformation visualization.

The developer must be able to isolate individual components without destroying the original model.
20.5 Automated eye quality checks
Flag:

* Eyeballs outside the orbital cavity.
* Incorrect eye convergence.
* Excessive sclera exposure.
* Missing eyelid geometry.
* Eyelid intersections.
* Eyelid gaps.
* Cornea intersections.
* Invalid iris positioning.
* Broken blinking.
* Unnatural left-right differences.
* Incorrect eye alignment.

Record the character seed and parameters for each failure.
21. REQUIRED QUALITY TESTS
Before accepting the implementation, generate at least 24 different eye configurations.
Every configuration must be inspected from:

1. Front.
2. Left three-quarter.
3. Right three-quarter.
4. Side.

Test each configuration with:

* Neutral expression.
* Blink.
* Squint.
* Wide-eyed expression.
* Looking upward.
* Looking downward.
* Looking sideways.

Test at least several different age groups and eyelid configurations.
Do not accept a system that produces good front-view eyes but broken profile geometry.
22. PERFORMANCE AND LEVEL OF DETAIL
The eye system must be efficient enough for NPC populations.
Use:

* Shared geometry.
* Shared shader programs.
* Efficient eye animation.
* Instanced components where suitable.
* Appropriate texture resolution.
* Distance-dependent detail.

At close distance:

* Full eye geometry.
* Detailed iris.
* Corneal reflections.
* Full eyelid animation.

At medium distance:

* Simplified iris detail.
* Reduced microdetail.
* Reduced animation complexity.

At long distance:

* Simplified eye representation.
* Correct overall eye position and silhouette.
* No visible protruding or broken components.

Never allow LOD transitions to change the apparent eye position or orientation.
23. IMPLEMENTATION ORDER
Implement in this sequence:

1. Anatomical orbital cavity.
2. Orbital rim and brow structure.
3. Eyeball positioning.
4. Sclera.
5. Cornea.
6. Iris.
7. Pupil.
8. Upper eyelid.
9. Lower eyelid.
10. Inner and outer canthi.
11. Eyelid folds.
12. Surrounding facial tissue.
13. Eyebrow geometry.
14. Eyelashes.
15. Eye material system.
16. Gaze and eye movement.
17. Blinking.
18. Morph-target integration.
19. Procedural eye variation.
20. Age variation.
21. Face Laboratory integration.
22. Automated quality control.
23. Performance optimisation.

Do not implement eye randomisation before the base anatomical eye is correct.
Do not implement detailed eye materials before the geometry is correct.
24. STRICT ACCEPTANCE CRITERIA
The implementation is complete only when:

1. Eyes are anatomically integrated into the skull.
2. Orbital cavities have believable depth and shape.
3. Eyeballs are correctly positioned.
4. Sclera does not look like white plastic.
5. Iris has convincing three-dimensional appearance.
6. Cornea produces subtle realistic reflections.
7. Eyelids wrap around the eyeball.
8. Eyelid margins connect naturally at both corners.
9. Upper and lower eyelids have proper volume.
10. Eye openings have natural proportions.
11. Brows and orbital structures form a coherent system.
12. Eye movements are coordinated.
13. Blinking works without visible gaps.
14. Eye expressions preserve character identity.
15. Procedural variation produces diverse but plausible eyes.
16. Age variation works.
17. The system performs correctly in the actual game environment.

FINAL ARTISTIC REQUIREMENT
The target is a believable human eye, not a beautiful isolated eyeball.
When viewing the finished character, the observer should perceive:

* A human skull.
* Realistic orbital depth.
* Soft tissue surrounding the eye.
* Eyelids naturally resting against the eyeball.
* An iris embedded behind the cornea.
* Natural eye moisture and reflections.
* A coherent relationship between eyes, eyebrows, nose and cheeks.

The eyes must feel like living anatomical structures.
Never solve an unnatural eye by simply changing the eyeball size, iris colour or eye texture. The orbital cavity, eyelids, surrounding tissue and eyeball must be designed as one integrated anatomical system.
