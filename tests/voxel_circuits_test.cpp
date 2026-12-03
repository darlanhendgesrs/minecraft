#include "../Source/Estratos/voxel_circuits.h"

#include <cassert>

int main() {
    using namespace estratos;
    VoxelWorld world;
    CircuitSignals signals;
    const auto place = [&](Cell cell, Block block) {
        world.Set(cell, block);
        signals.emplace(cell, 0);
    };
    bool trigger = true;
    const auto step = [&] {
        signals = StepCircuit(world, signals, [&](Cell, Block) { return trigger; });
    };
    place({15,0,0}, Block::SwitchOn);
    place({16,0,0}, Block::Wire);
    place({17,0,0}, Block::SignalRepeater);
    place({18,0,0}, Block::AndGate);
    place({18,-1,0}, Block::PulseButton);
    place({19,0,0}, Block::LampOff);
    place({17,1,0}, Block::LampOff);
    place({40,0,0}, Block::PressureSensor);
    place({41,0,0}, Block::LampOff);
    place({50,0,0}, Block::CircuitClock);
    place({51,0,0}, Block::LampOff);
    for (int i = 0; i < 5; ++i) { step(); }
    assert(signals.at({16,0,0}) == 14);
    assert(signals.at({17,0,0}) == 15);
    assert(signals.at({19,0,0}) == 15);
    assert(signals.at({17,1,0}) == 0);
    assert(signals.at({41,0,0}) == 15 && signals.at({51,0,0}) == 15);
    trigger = false;
    for (int i = 0; i < 3; ++i) { step(); }
    assert(signals.at({19,0,0}) == 0 && signals.at({41,0,0}) == 0 && signals.at({51,0,0}) == 0);
    trigger = true;
    world.Set({15,0,0}, Block::SwitchOff);
    for (int i = 0; i < 5; ++i) { step(); }
    assert(signals.at({19,0,0}) == 0);
}
