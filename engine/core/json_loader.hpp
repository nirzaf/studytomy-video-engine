#pragma once

#include "engine/core/types.hpp"
#include <string>

namespace studytomy {

struct LoadResult {
    bool ok{false};
    CompiledTimeline timeline;
    std::string error;
};

/// Parses and strictly validates a compiled timeline JSON file.
LoadResult LoadCompiledTimelineFromFile(const std::string& path);

/// Parses and strictly validates a compiled timeline JSON string.
LoadResult LoadCompiledTimelineFromString(const std::string& jsonText);

/// Maps string to SceneType (throws/returns false on unknown type).
bool ParseSceneType(const std::string& value, SceneType& out);

/// Maps string to EasingType.
bool ParseEasingType(const std::string& value, EasingType& out);

} // namespace studytomy
