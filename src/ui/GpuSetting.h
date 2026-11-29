#pragma once

// The graphics card the user picked under View ▸ Graphics card, kept in the
// app's settings (gpu/…), not in the project: the GPU is the machine's, and a
// project opened on another computer mustn't ask for a card it doesn't have.
// It applies from the next start -- everything on the GPU (the viewport, the
// decoders, the stitch, the encoder) is made on one device for the process.

#include "../core/GpuChoice.h"

#include <optional>

namespace gpusetting {

// The saved GPU, if one is (none: Automatic).
std::optional<core::GpuPreference> saved();

// Hands the saved GPU to core::gpuChoice(); main() calls it before anything
// opens Vulkan.
void applyAtStartup();

// Saves `gpu`, nullptr for Automatic.
void save(const core::GpuInfo *gpu);

// What the next start would run on with `preference` (nullptr: Automatic),
// given this machine's GPUs and the environment: nullptr without a GPU.
const core::GpuInfo *nextStartGpu(const core::GpuPreference *preference);

} // namespace gpusetting
