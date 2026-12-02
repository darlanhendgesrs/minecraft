#include "../Source/Estratos/chunk_streaming.h"

#include <cassert>
#include <climits>

int main() {
    using namespace estratos;
    const Cell player{0, 0, 0};
    const Cell next{-16, 0, 0};
    const Cell farEdge{32, 0, 0};
    assert(ChunkDistance(next, player) == ImmediateChunkDistance);
    assert(ChunkDistance(farEdge, player) == LoadChunkDistance);
    assert(ChunkDistance(farEdge, next) == RetainChunkDistance);
    assert(ChunkDistance(farEdge, {-32, 0, 0}) > RetainChunkDistance);
    assert(ChunkDistance({0, 0, -16}, player) == ImmediateChunkDistance);
    assert(ChunkDistance({INT_MIN, 0, 0}, {INT_MAX, 0, 0}) > INT_MAX);
}
