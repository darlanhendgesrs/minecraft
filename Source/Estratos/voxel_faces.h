#pragma once

#include "voxel_world.h"

namespace estratos {

template <typename Visitor>
void VisitExposedChunkFaces(const VoxelWorld& world, Cell origin, Visitor visit) {
    constexpr Cell directions[] = {{1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}};
    for (int z = 0; z < VoxelWorld::ChunkSize; ++z) {
        for (int y = 0; y < VoxelWorld::ChunkSize; ++y) {
            for (int x = 0; x < VoxelWorld::ChunkSize; ++x) {
                const Cell cell{origin.x+x, origin.y+y, origin.z+z};
                const Block block = world.Get(cell);
                if (block == Block::Air) {
                    continue;
                }
                for (const Cell normal : directions) {
                    if (world.Get({cell.x+normal.x, cell.y+normal.y, cell.z+normal.z}) == Block::Air) {
                        visit(cell, normal, block);
                    }
                }
            }
        }
    }
}

}
