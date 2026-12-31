# Novy Lany: the plan of the world

The Ukrainian countryside of about 1900 to 1920, in a universe where technology went on for thousands of years and people kept their way of living.
Nobody fights, nothing has to be done. One walks.

## 1. How "20 km by hand" and "endless" go together

The land has no edge and is never stored: every hill, road, village and tree follows from its place and one seed, so whatever is left behind comes back
the same. Over it lies a lattice of **places**, one in every 1500 m, joined by winding roads.

* **The loop**: sixteen of those places round the start are set by hand. The road through them is closed, more than 20 km long, and is what the walker takes.
* **Everywhere else** places are dealt by the seed: villages, farms, harbours, mills, churches, woods. They come into being as one walks toward them.

`lanymap.exe map.png x0 z0 metres pixels` draws the real thing from above. `NovyLany.exe --survey --log walk.log` walks the loop without a picture and says where he gets stuck.

What the ground plan must keep to is in [WORLD-RULES.md](WORLD-RULES.md).

## 2. Geography

* The sea is in the **south**, along the whole world; the shore winds, now a cliff of 40 m, now a cove with a beach. Inland the ground rolls, 10 to 60 m.
* Rivers wind, join on the way down and grow, and part into deltas before the sea. Where a road meets one there is a bridge.
* The sun rises on the left and sets on the right of somebody who looks out to sea.
* Over the sea, five to seven kilometres off, hang the great old cities. One is always there from the loop; others along the coast.

## 3. The loop

Lattice places, west to east (i) and from the coast inland (row 0 is the coast). In the order they are walked:

| # | Place | Kind | What is seen there |
|---|---|---|---|
| 1 | (0,0) | Novy Lany | the old village by the sea, a boat on the grass, the fortress over the water: the opening picture |
| 2 | (1,0) | Harbour | piers, nets, boats, lamps; the road is close to the water |
| 3 | (2,0) | Cliffs | the road climbs; grass, stone, great birds |
| 4 | (3,0) | Lighthouse | the highest point of the shore, the widest view |
| 5 | (3,1) | Meadow | poppies, cornflowers, a standing stone |
| 6 | (4,1) | Farmstead | orchard, hives, a greenhouse |
| 7 | (4,2) | Harvest | wheat to the horizon, the great harvester, reapers |
| 8 | (3,2) | Mills | windmills, sunflowers, sheep |
| 9 | (3,3) | Village | the secluded village, warm in the evening |
| 10 | (2,3) | Ruins | walls in the forest, older than anybody knows |
| 11 | (1,3) | Forest | the pilgrims' road under the trees |
| 12 | (1,2) | Church | on its hill, green domes |
| 13 | (2,2) | Orchards | apple trees in rows, robots that tend them |
| 14 | (2,1) | Village | with a pond and a smithy |
| 15 | (1,1) | Fields | rye, flax, a lone farm, the fortress far off over the land |
| 16 | (0,1) | Plateau | open grass; down the road the sea comes back into sight |

The loop doubles back on itself (a maze, not a ring): the same fortress is seen from sixteen sides, near and far, over water, wheat, roofs and trees.

## 4. What it is made of

* **Houses** (khaty): whitewashed clay on a coloured plinth, hipped thatch with thick eaves, small windows with blue, green or dark frames, shutters, a clay bench along
  the wall. Eight plans, and paint, age and size by the house. Behind them barns and sheds, wells, wattle and picket fences, haystacks, woodpiles, carts.
* **People**: linen, embroidered shirts, waistcoats, skirts and aprons, headscarves, straw hats, caps, boots. They work, walk, sit, fish; at night they are at home.
* **Machines**: quiet, worn, painted or ceramic, each made for its work: the harvester, humanoid field hands, carts that go by themselves, basket carriers, orchard spiders,
  drones over the crops. The walker has one too, on four legs, with an aerial. No neon, no holograms, no weapons.
* **Animals**: sheep, hens, storks; and what never was on Earth: long-winged sea birds, crested waders, tall grazers with branching horns.
* **Plants**: poplar, willow, oak, birch, apple, cherry, pine, guelder rose, hollyhock, sunflower; wheat, rye, flax; poppies, cornflowers, daisies.

## 5. Light

Natural and a little faded: ivory, pale sky, muted sea, gold, whitewash, thatch. Distance goes soft and cool. By evening the windows and lamps are the warmest thing
in the picture. The night is readable: moon, stars, windows. Weather: clear, soft cloud, morning mist, light rain and the wet road after it.

## 6. Technically

* Ground: a quadtree of tiles, 64 m to 16 km, made on the worker threads (height, colour); each grows into the coarser one before it is replaced, so nothing jumps.
* Things: placed by cells of 128 m; meshes made once at the start; instanced; three levels of detail that dissolve into one another.
* Grass and crops: tufts by cells of 16 m round the camera, thinning with distance.
* Physics: the walker has weight, steps, slopes, jumps, wades and swims; walls and trees stop him. Barrels, crates, pumpkins, baskets are bodies that tumble, roll, float,
  and can be picked up and thrown.


## 7. How far it is (30 December 2026)

**Done, and checked:** the loop, 26.2 km, walked end to end in the simulation (never stuck, never in the water); endless land that comes back the same; roads, fields,
forks, woods and rivers after the rules; two roads along the shore and six into the mainland; villages of 10 to 40 houses with churches, khutory, markets, wells,
bridges, ponds, mills, harbours; day, night and rain; walking, swimming, the cart, the machine on four legs.

**Prototype: there, but rough or little tried:** people's work and daily hours; loose things and throwing; the cart; sound (made by the program, never judged by ear);
the film; trees and faces from close by; the robots' and animals' movements; game pad and joystick.

**Not tried at all:** the headset; graphics cards other than an RTX 3080 Ti; an hour of running; the far mainland beyond a few places seen on the map.

**Planned:** going into houses, speaking with people, seasons, saving where one is, anything that makes it a game rather than a walk.
