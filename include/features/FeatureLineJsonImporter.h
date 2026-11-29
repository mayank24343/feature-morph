#pragma once
#include <string>
#include <vector>
#include "features/FeatureLinePair.h"

namespace morph {
// Reads the feature_line_pairs.json schema produced by the 8A.2 Python tool.
// Parsing is transactional: callers only replace editor state after success.
class FeatureLineJsonImporter {
public:
    static std::vector<FeatureLinePair> load(const std::string& path);
};
} // namespace morph
