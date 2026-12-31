// Who a face belongs to: the whole of it in one record, always the same from the same number; how it is written down and read again; what passes over it (the presets);
// and the looking-over that says what is wrong with one. docs/FACES.md.
#pragma once

#include <string>
#include <vector>

#include "world/head.hpp"

namespace lany {

struct Face {
    std::uint64_t seed = 0;
    int type = 0;                      // which of the nine ways a face is built it lies nearest
    float age = 0.25f, woman = 0.0f, child = 0.0f;       // 0 .. 1
    Identity shape{}, uneven{};
    Vec3 skin{0.47f, 0.262f, 0.176f}, hair{0.070f, 0.042f, 0.024f}, iris{0.10f, 0.085f, 0.055f};
    float rough = 0.55f, detail = 0.5f, freckles = 0.0f, blush = 0.5f, lips = 0.5f, brows = 0.5f, shaved = 0.0f, lashes = 0.5f;
    void bound();                      // every measure within what a head can be
};

extern const char* const kTypeName[9];
// she, age, child: given by who wears it; the rest from the number.
// (type: -1, the number chooses it; 0 .. 8, that one)
// how lean (-1) or heavy (+1) somebody is: the body and the face are built by the one number
float buildOf(std::uint64_t seed);
Face faceOfSeed(std::uint64_t seed, bool she, float age, float child, int type = -1);
// The sex, the age and the childhood said in the shape itself (after they are changed by hand).
void settle(Face& f);

std::string written(const Face& f);                                        // the whole record, a line a thing
bool read(const std::string& text, Face& f);

extern const char* const kMoodName[13];
Expression mood(int k, float time = 0.0f);                                 // neutral, the smiles, ... talking (which moves with the time)

struct Fault { std::string category, detail; };
std::vector<Fault> lookOver(const HeadShape& h, const Face& f);            // empty: it passes
// The net as it stands for one head. open: rims of openings (the neck, the lids, the mouth and the ears have them); branched: edges with more than two triangles;
// pieces: parts that hang together; thin: triangles of no area; backward: corners whose way out is not that of a neighbour; uv: not numbers; through: edges that pass through a
// triangle they do not belong to (of the skin only).
struct MeshReport { int corners = 0, triangles = 0, open = 0, branched = 0, pieces = 0, thin = 0, backward = 0, uv = 0, through = 0; };
MeshReport meshReport(const HeadShape& h, const Face& f, const Expression& e = {});
// Keeps an expression to what a face can do: lips that are shut cannot be closed further, only against an open jaw.
inline void seemly(Expression& e) { e[EClose] = e[EClose] < e[EJawOpen] ? e[EClose] : e[EJawOpen]; }
// What a face measures, for comparing one build with another: distances between its named places, in millimetres.
std::vector<std::pair<std::string, float>> measures(const HeadShape& h, const Face& f);

}  // namespace lany
