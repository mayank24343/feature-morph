#pragma once

#include <cstddef>
#include <vector>

#include "features/FeatureLinePair.h"

namespace morph {

class FeatureLineSet {
public:
    void add(const FeatureLinePair& pair);
    void update(std::size_t index, const FeatureLinePair& pair);
    void remove(std::size_t index);
    void clear();

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    const FeatureLinePair& at(std::size_t index) const;
    const std::vector<FeatureLinePair>& lines() const noexcept;

private:
    std::vector<FeatureLinePair> lines_;
};

} // namespace morph
