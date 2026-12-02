#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <tuple>

namespace estratos {

enum class Block : std::uint8_t { Air, Shale, Crystal, Bark, Leaves, Grass, Slate, CrystalOre };

struct Cell {
    int x;
    int y;
    int z;

    bool operator<(const Cell& other) const {
        return std::tie(x, y, z) < std::tie(other.x, other.y, other.z);
    }
};

class VoxelWorld {
public:
    static constexpr int ChunkSize = 16;

    Block Get(Cell cell) const {
        const auto chunk = chunks_.find(ChunkAt(cell));
        return chunk == chunks_.end() ? Block::Air : chunk->second.blocks[Index(cell)];
    }

    bool Set(Cell cell, Block block) {
        const Cell key = ChunkAt(cell);
        auto chunk = chunks_.find(key);
        if (chunk == chunks_.end()) {
            if (block == Block::Air) {
                return false;
            }
            chunk = chunks_.try_emplace(key).first;
        }

        Chunk& data = chunk->second;
        Block& current = data.blocks[Index(cell)];
        if (current == block) {
            return false;
        }
        if (current == Block::Air) {
            ++data.occupied;
        } else if (block == Block::Air) {
            --data.occupied;
        }
        current = block;
        if (data.occupied == 0) {
            chunks_.erase(chunk);
        }
        return true;
    }

    template <typename Visitor>
    void VisitChunkOrigins(Visitor visit) const {
        for (const auto& entry : chunks_) {
            const Cell& key = entry.first;
            visit(Cell{key.x * ChunkSize, key.y * ChunkSize, key.z * ChunkSize});
        }
    }

    VoxelWorld SnapshotForMeshing(Cell origin) const {
        VoxelWorld snapshot;
        const Cell key = ChunkAt(origin);
        constexpr Cell offsets[] = {{0,0,0}, {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}};
        for (const Cell offset : offsets) {
            const Cell neighbor{key.x + offset.x, key.y + offset.y, key.z + offset.z};
            const auto chunk = chunks_.find(neighbor);
            if (chunk != chunks_.end()) {
                snapshot.chunks_.emplace(neighbor, chunk->second);
            }
        }
        return snapshot;
    }

    std::size_t ChunkCount() const { return chunks_.size(); }

private:
    struct Chunk {
        std::array<Block, ChunkSize * ChunkSize * ChunkSize> blocks{};
        std::size_t occupied = 0;
    };

    static int ChunkCoordinate(int coordinate) {
        const int quotient = coordinate / ChunkSize;
        return coordinate % ChunkSize < 0 ? quotient - 1 : quotient;
    }

    static int LocalCoordinate(int coordinate) {
        const int remainder = coordinate % ChunkSize;
        return remainder < 0 ? remainder + ChunkSize : remainder;
    }

    static Cell ChunkAt(Cell cell) {
        return {ChunkCoordinate(cell.x), ChunkCoordinate(cell.y), ChunkCoordinate(cell.z)};
    }

    static std::size_t Index(Cell cell) {
        return LocalCoordinate(cell.x)
            + ChunkSize * (LocalCoordinate(cell.y) + ChunkSize * LocalCoordinate(cell.z));
    }

    std::map<Cell, Chunk> chunks_;
};

}
