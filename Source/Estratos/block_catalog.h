#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace estratos {

enum class Block : std::uint8_t {
    Air = 0, Shale = 1, Crystal = 2, Bark = 3, Leaves = 4,
    Grass = 5, Slate = 6, CrystalOre = 7, PaleBark = 8, NeedleLeaves = 9, MeadowTuft = 10, MeadowFlower = 11, Water = 12, Sand = 13, DryGrass = 14, Peat = 15, DesertPlant = 16, SwampFungus = 17, Snow = 18, TilledSoil = 19, Planks = 20, Workbench = 21, BerrySeedling = 22, BerryGrowing = 23, BerryRipe = 24, CerealSeedling = 25, CerealGrowing = 26, CerealRipe = 27, RootSeedling = 28, RootGrowing = 29, RootRipe = 30, SupplyCache = 31,
    Wire = 32, SwitchOff = 33, SwitchOn = 34, PulseButton = 35, PressureSensor = 36, SignalRepeater = 37, AndGate = 38, LampOff = 39, LampOn = 40, CircuitClock = 41, AmberOre = 42
};

enum class Tool : int { Hand, Axe, Pickaxe, Shovel, Hoe };
enum class Resource { None, Rock, Crystal, Wood, Sapling, Planks, Workbench, Amber };

struct BlockDefinition {
    Block id;
    bool solid;
    Resource drop;
    unsigned dropInterval;
    double handSeconds;
    Tool preferredTool;
    double toolSeconds;
    std::array<float, 3> color;
};

inline constexpr std::array<BlockDefinition, 43> BlockCatalog{{
    {Block::Air,        false, Resource::None,    1, 0.0,  Tool::Hand,    0.0,  {0, 0, 0}},
    {Block::Shale,      true,  Resource::Rock,    1, 1.1,  Tool::Pickaxe, .35,  {.28f, .52f, .34f}},
    {Block::Crystal,    true,  Resource::Crystal, 1, 1.65, Tool::Pickaxe, .55,  {.16f, .75f, .95f}},
    {Block::Bark,       true,  Resource::Wood,    1, 1.0,  Tool::Axe,     .35,  {.38f, .17f, .065f}},
    {Block::Leaves,     true,  Resource::Sapling, 4, .22,  Tool::Hand,    .22,  {.10f, .61f, .17f}},
    {Block::Grass,      true,  Resource::Rock,    1, .45,  Tool::Hand,    .45,  {.31f, .65f, .17f}},
    {Block::Slate,      true,  Resource::Rock,    1, 1.1,  Tool::Pickaxe, .35,  {.38f, .40f, .46f}},
    {Block::CrystalOre, true,  Resource::Crystal, 1, 1.65, Tool::Pickaxe, .55,  {.15f, .46f, .85f}},
    {Block::PaleBark,   true,  Resource::Wood,    1, 1.0,  Tool::Axe,     .35,  {.76f, .65f, .48f}},
    {Block::NeedleLeaves, true, Resource::Sapling, 4, .22, Tool::Hand,   .22,  {.06f, .35f, .24f}},
    {Block::MeadowTuft,  false, Resource::None, 1, 0.0, Tool::Hand, 0.0, {.22f, .58f, .10f}},
    {Block::MeadowFlower,false, Resource::None, 1, 0.0, Tool::Hand, 0.0, {.97f, .50f, .71f}},
    {Block::Water,      false, Resource::None, 1, 0.0, Tool::Hand, 0.0, {.045f, .32f, .67f}},
    {Block::Sand,       true,  Resource::Rock, 1, .40, Tool::Shovel, .14, {.83f, .65f, .37f}},
    {Block::DryGrass,   true,  Resource::Rock, 1, .45, Tool::Hand, .45, {.64f, .53f, .23f}},
    {Block::Peat,       true,  Resource::Rock, 1, .45, Tool::Hand, .45, {.21f, .29f, .16f}},
    {Block::DesertPlant,false, Resource::None, 1, 0.0, Tool::Hand, 0.0, {.17f, .43f, .25f}},
    {Block::SwampFungus,false, Resource::None, 1, 0.0, Tool::Hand, 0.0, {.88f, .35f, .19f}},
    {Block::Snow,       true,  Resource::None, 1, .30, Tool::Shovel, .14, {.86f, .92f, .98f}},
    {Block::TilledSoil, true, Resource::Rock, 1, .40, Tool::Shovel, .16, {.34f, .21f, .12f}},
    {Block::Planks, true, Resource::Planks, 1, .85, Tool::Axe, .30, {.66f, .44f, .24f}},
    {Block::Workbench, true, Resource::Workbench, 1, 1.0, Tool::Axe, .35, {.52f, .33f, .16f}},
    {Block::BerrySeedling, false, Resource::None, 1, 0, Tool::Hand, 0, {.30f, .65f, .13f}},
    {Block::BerryGrowing, false, Resource::None, 1, 0, Tool::Hand, 0, {.15f, .48f, .12f}},
    {Block::BerryRipe, false, Resource::None, 1, 0, Tool::Hand, 0, {.70f, .12f, .30f}},
    {Block::CerealSeedling, false, Resource::None, 1, 0, Tool::Hand, 0, {.46f, .66f, .18f}},
    {Block::CerealGrowing, false, Resource::None, 1, 0, Tool::Hand, 0, {.58f, .65f, .22f}},
    {Block::CerealRipe, false, Resource::None, 1, 0, Tool::Hand, 0, {.88f, .68f, .22f}},
    {Block::RootSeedling, false, Resource::None, 1, 0, Tool::Hand, 0, {.29f, .54f, .19f}},
    {Block::RootGrowing, false, Resource::None, 1, 0, Tool::Hand, 0, {.15f, .55f, .27f}},
    {Block::RootRipe, false, Resource::None, 1, 0, Tool::Hand, 0, {.89f, .32f, .11f}},
    {Block::SupplyCache, true, Resource::None, 1, .8, Tool::Axe, .35, {.75f, .51f, .16f}},
    {Block::Wire, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.37f,.14f,.12f}},
    {Block::SwitchOff, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.29f,.30f,.34f}},
    {Block::SwitchOn, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.16f,.66f,.30f}},
    {Block::PulseButton, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.46f,.31f,.18f}},
    {Block::PressureSensor, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.20f,.48f,.54f}},
    {Block::SignalRepeater, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.57f,.34f,.23f}},
    {Block::AndGate, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.46f,.25f,.56f}},
    {Block::LampOff, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.36f,.33f,.24f}},
    {Block::LampOn, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {1.f,.82f,.29f}},
    {Block::CircuitClock, true, Resource::Rock, 1, .6, Tool::Pickaxe, .25, {.23f,.59f,.69f}},
    {Block::AmberOre, true, Resource::Amber, 1, 2.0, Tool::Pickaxe, .75, {.93f,.48f,.10f}}
}};

constexpr bool IsMeadowPlant(Block block) {
    return block == Block::MeadowTuft || block == Block::MeadowFlower;
}

constexpr bool IsBerryCrop(Block block) {
    return block == Block::BerrySeedling || block == Block::BerryGrowing || block == Block::BerryRipe;
}

constexpr bool IsCerealCrop(Block block) {
    return block == Block::CerealSeedling || block == Block::CerealGrowing || block == Block::CerealRipe;
}

constexpr bool IsRootCrop(Block block) {
    return block == Block::RootSeedling || block == Block::RootGrowing || block == Block::RootRipe;
}

constexpr bool IsCrop(Block block) { return IsBerryCrop(block) || IsCerealCrop(block) || IsRootCrop(block); }

constexpr Block PlantSubstrate(Block block) {
    if (IsCrop(block)) { return Block::TilledSoil; }
    if (IsMeadowPlant(block)) { return Block::Grass; }
    if (block == Block::DesertPlant) { return Block::Sand; }
    if (block == Block::SwampFungus) { return Block::Peat; }
    return Block::Air;
}

constexpr bool IsKnownBlock(int id) {
    return id >= 0 && static_cast<std::size_t>(id) < BlockCatalog.size()
        && static_cast<int>(BlockCatalog[static_cast<std::size_t>(id)].id) == id;
}

constexpr const BlockDefinition& DefinitionFor(Block block) {
    return BlockCatalog[IsKnownBlock(static_cast<int>(block)) ? static_cast<std::size_t>(block) : 0];
}

constexpr bool CanMine(Block block, Tool tool) {
    return (block != Block::CrystalOre && block != Block::AmberOre) || tool == Tool::Pickaxe;
}

constexpr double MiningSeconds(Block block, Tool tool) {
    const auto& definition = DefinitionFor(block);
    return definition.preferredTool == tool ? definition.toolSeconds : definition.handSeconds;
}

}
