#include "../Source/Estratos/footstep_audio.h"

using namespace estratos;
static_assert(FootstepFor(Block::Slate).toneHz > FootstepFor(Block::Planks).toneHz);
static_assert(FootstepFor(Block::Planks).toneHz > FootstepFor(Block::Sand).toneHz);
static_assert(FootstepFor(Block::Snow).duration > FootstepFor(Block::Grass).duration);

int main() {}
