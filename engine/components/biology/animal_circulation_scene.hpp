#pragma once

#include "engine/animation/timeline.hpp"
#include "engine/typography/text_block.hpp"

namespace studytomy {

void RenderAnimalCirculationScene(
    const CompiledTimeline& timeline,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    int width,
    int height
);

} // namespace studytomy
