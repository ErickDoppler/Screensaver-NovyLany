# Credits for head models

## GNM Head: the game's head

The one head of every person is **GNM Head** version 3.0 by Google, **Apache License 2.0**; the licence text is in [licences/GNM-Apache-2.0.txt](licences/GNM-Apache-2.0.txt) and is copied beside the built program.

- `docs/Models/GNM/gnm_head.npz` (53 MB), from https://huggingface.co/google/gnm-v3, SHA-256 `2c2a86cfcc511bc636af4f1b5467b36c78fc0af36f9d65f72e28bb69ae62159d` (matches the published checksum).
- `docs/Models/GNM/sampler/identity_decoder_model.npz` (1.2 MB), from `gnm/shape/data/semantic_sampler/` in https://github.com/google/GNM, git blob `4d216b400b040c2f126c248c338156d88ed63a99`, same licence.
- **Changed here** (`tools/gnm/convert.py`, which writes `src/world/gnmhead.bin`): the mean male and female White heads taken from the sampler; turned into the game's frame; shoulders and the balls of the eyes left out; an upper chest, shoulders and collarbones added by this project, carried on from the neck's open rim; neck shapes added by this project ([NECK.md](NECK.md)); eye openings widened; lips parted by a hair; fewer-cornered forms made; the named measures solved as directions in GNM's identity space; child and old-age shapes, lids and expressions added by this project.

## The share-alike reference models (no longer in the game's head)

Earlier builds shaped their head from `docs/Models/Lady` (Woman2 to Woman5) and `docs/Models/MAN` (Man1, Man3Bearded, Man4, Man5), which are under a share-alike licence. Those surfaces (`womansurface.hpp`, `mansurface.hpp`) are removed, and `tools/gnm/old.txt` was made from the old head without them.

- The bounds and base types in `src/world/face.cpp` were set while comparing with those models ([FACE-REFERENCES.md](FACE-REFERENCES.md)); they are numbers about proportion, not their shapes.
- The model files are still in `docs/Models`: before giving out the project folder, fill in each one's author, source link and licence, or leave them out.
