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
                if (!DefinitionFor(block).solid && block != Block::Water) {
                    continue;
                }
                for (const Cell normal : directions) {
                    const auto neighbor = world.Get({cell.x+normal.x, cell.y+normal.y, cell.z+normal.z});
                    if (!DefinitionFor(neighbor).solid && !(block == Block::Water && neighbor == Block::Water)) {
                        visit(cell, normal, block);
                    }
                }
            }
        }
    }
}

struct VoxelQuad {
    Cell cell;
    Cell normal;
    Cell width;
    Cell height;
    Block material;
};

template <typename Visitor>
void VisitMergedChunkFaces(const VoxelWorld& world, Cell origin, Visitor visit) {
    constexpr int size = VoxelWorld::ChunkSize;
    // One mask per axis, direction and slice. Each cell belongs to at most one quad.
    std::array<Block, 6 * size * size * size> masks{};
    const auto at = [&masks](int axis, int side, int slice, int u, int v) -> Block& {
        return masks[((axis * 2 + side) * size + slice) * size * size + v * size + u];
    };
    VisitExposedChunkFaces(world, origin, [&](Cell cell, Cell normal, Block material) {
        const int offset[] = {cell.x - origin.x, cell.y - origin.y, cell.z - origin.z};
        const int direction[] = {normal.x, normal.y, normal.z};
        const int axis = normal.x != 0 ? 0 : (normal.y != 0 ? 1 : 2);
        at(axis, direction[axis] > 0, offset[axis], offset[(axis + 1) % 3], offset[(axis + 2) % 3]) = material;
    });
    for (int axis = 0; axis < 3; ++axis) {
        const int uAxis = (axis + 1) % 3;
        const int vAxis = (axis + 2) % 3;
        for (int side = 0; side < 2; ++side) {
            for (int slice = 0; slice < size; ++slice) {
                for (int v = 0; v < size; ++v) {
                    for (int u = 0; u < size; ++u) {
                        const Block material = at(axis, side, slice, u, v);
                        if (material == Block::Air) { continue; }
                        int width = 1;
                        while (u + width < size && at(axis, side, slice, u + width, v) == material) {
                            ++width;
                        }
                        int height = 1;
                        for (; v + height < size; ++height) {
                            int col = 0;
                            while (col < width && at(axis, side, slice, u + col, v + height) == material) {
                                ++col;
                            }
                            if (col != width) { break; }
                        }
                        for (int row = 0; row < height; ++row) {
                            for (int col = 0; col < width; ++col) {
                                at(axis, side, slice, u + col, v + row) = Block::Air;
                            }
                        }
                        int position[] = {origin.x, origin.y, origin.z};
                        position[axis] += slice;
                        position[uAxis] += u;
                        position[vAxis] += v;
                        int normal[3]{}, spanU[3]{}, spanV[3]{};
                        normal[axis] = side ? 1 : -1;
                        spanU[uAxis] = width;
                        spanV[vAxis] = height;
                        visit(VoxelQuad{
                            {position[0], position[1], position[2]},
                            {normal[0], normal[1], normal[2]},
                            {spanU[0], spanU[1], spanU[2]},
                            {spanV[0], spanV[1], spanV[2]}, material});
                    }
                }
            }
        }
    }
}

}
