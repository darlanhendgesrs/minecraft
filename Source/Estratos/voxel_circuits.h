#pragma once

#include "voxel_world.h"

#include <algorithm>

namespace estratos {

constexpr Block CircuitPalette[] = {Block::Wire, Block::SwitchOff, Block::PulseButton,
    Block::PressureSensor, Block::SignalRepeater, Block::AndGate, Block::LampOff, Block::CircuitClock};
constexpr int MaxSignal = 15;

constexpr bool IsCircuit(Block block) {
    return block >= Block::Wire && block <= Block::CircuitClock;
}

using CircuitSignals = std::map<Cell, int>;

template <typename ActiveSource>
CircuitSignals StepCircuit(const VoxelWorld& world, const CircuitSignals& previous, ActiveSource active) {
    CircuitSignals next;
    for (const auto& entry : previous) {
        const Cell cell = entry.first;
        const Block block = world.Get(cell);
        const auto input = [&](Cell source) {
            const auto found = previous.find(source);
            if (found == previous.end()) { return 0; }
            const auto kind = world.Get(source);
            if (kind == Block::LampOff || kind == Block::LampOn) { return 0; }
            if ((kind == Block::SignalRepeater || kind == Block::AndGate) &&
                !(source.x + 1 == cell.x && source.y == cell.y && source.z == cell.z)) {
                return 0;
            }
            return found->second;
        };
        int level = 0;
        switch (block) {
            case Block::SwitchOn: level = MaxSignal; break;
            case Block::PulseButton:
            case Block::PressureSensor:
            case Block::CircuitClock: level = active(cell, block) ? MaxSignal : 0; break;
            case Block::SignalRepeater:
                level = input({cell.x - 1, cell.y, cell.z}) > 0 ? MaxSignal : 0;
                break;
            case Block::AndGate:
                level = input({cell.x - 1, cell.y, cell.z}) > 0 &&
                    input({cell.x, cell.y - 1, cell.z}) > 0 ? MaxSignal : 0;
                break;
            case Block::Wire:
            case Block::LampOff:
            case Block::LampOn: {
                constexpr Cell offsets[] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
                for (const Cell offset : offsets) {
                    level = std::max(level, input({cell.x + offset.x, cell.y + offset.y, cell.z + offset.z}));
                }
                if (block == Block::Wire) { level = std::max(0, level - 1); }
                break;
            }
            default: break;
        }
        next.emplace(cell, level);
    }
    return next;
}

}
