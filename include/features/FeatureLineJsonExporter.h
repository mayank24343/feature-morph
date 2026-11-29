#pragma once
#include <string>
#include "features/FeatureLineSet.h"

namespace morph {
class FeatureLineJsonExporter {
public:
    static void save(const std::string& path, const FeatureLineSet& pairs,
                     int imageAWidth, int imageAHeight,
                     int imageBWidth, int imageBHeight,
                     const std::string& imageAPath,
                     const std::string& imageBPath);
};
} // namespace morph
