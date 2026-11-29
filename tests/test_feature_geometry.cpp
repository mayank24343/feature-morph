#include <cmath>
#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "features/FeatureLine.h"
#include "features/FeatureLinePair.h"
#include "features/FeatureLineSet.h"
#include "features/LineInterpolator.h"
#include "morph/WarpMath.h"
#include "morph/MultiLineWarpMath.h"

namespace {

int failures = 0;

void expectNear(float actual, float expected, const std::string& label) {
    constexpr float epsilon = 1e-4f;
    if (std::fabs(actual - expected) > epsilon) {
        std::cerr << "[FAIL] " << label
                  << ": expected " << expected
                  << ", got " << actual << '\n';
        ++failures;
    } else {
        std::cout << "[PASS] " << label << '\n';
    }
}

template <typename ExceptionType>
void expectThrows(
    const std::function<void()>& function,
    const std::string& label
) {
    try {
        function();
        std::cerr << "[FAIL] " << label << ": expected exception\n";
        ++failures;
    } catch (const ExceptionType&) {
        std::cout << "[PASS] " << label << '\n';
    } catch (...) {
        std::cerr << "[FAIL] " << label << ": wrong exception type\n";
        ++failures;
    }
}

} // namespace

int main() {
    using namespace morph;

    const FeatureLine line{{0.0f, 0.0f}, {3.0f, 4.0f}};
    expectNear(line.length(), 5.0f, "line length");
    expectNear(line.direction().x, 3.0f, "direction x");
    expectNear(line.direction().y, 4.0f, "direction y");
    expectNear(line.midpoint().x, 1.5f, "midpoint x");
    expectNear(line.midpoint().y, 2.0f, "midpoint y");
    if (line.isDegenerate()) {
        std::cerr << "[FAIL] nonzero line incorrectly marked degenerate\n";
        ++failures;
    } else {
        std::cout << "[PASS] nonzero line is not degenerate\n";
    }

    const FeatureLinePair pair{
        FeatureLine{{0.0f, 0.0f}, {10.0f, 0.0f}},
        FeatureLine{{10.0f, 20.0f}, {30.0f, 20.0f}}
    };

    const FeatureLine atStart = LineInterpolator::interpolate(pair, 0.0f);
    expectNear(atStart.p.x, 0.0f, "t=0 preserves source P.x");
    expectNear(atStart.q.x, 10.0f, "t=0 preserves source Q.x");

    const FeatureLine halfway = LineInterpolator::interpolate(pair, 0.5f);
    expectNear(halfway.p.x, 5.0f, "t=0.5 interpolates P.x");
    expectNear(halfway.p.y, 10.0f, "t=0.5 interpolates P.y");
    expectNear(halfway.q.x, 20.0f, "t=0.5 interpolates Q.x");
    expectNear(halfway.q.y, 10.0f, "t=0.5 interpolates Q.y");

    const FeatureLine atEnd = LineInterpolator::interpolate(pair, 1.0f);
    expectNear(atEnd.p.x, 10.0f, "t=1 preserves destination P.x");
    expectNear(atEnd.q.x, 30.0f, "t=1 preserves destination Q.x");

    expectThrows<std::out_of_range>(
        [&] { (void)LineInterpolator::interpolate(pair, -0.1f); },
        "reject t below zero"
    );
    expectThrows<std::out_of_range>(
        [&] { (void)LineInterpolator::interpolate(pair, 1.1f); },
        "reject t above one"
    );

    FeatureLineSet set;
    set.add(pair);
    if (set.size() != 1 || set.empty()) {
        std::cerr << "[FAIL] FeatureLineSet add/size\n";
        ++failures;
    } else {
        std::cout << "[PASS] FeatureLineSet add/size\n";
    }

    const FeatureLinePair secondPair{
        FeatureLine{{1.0f, 1.0f}, {2.0f, 2.0f}},
        FeatureLine{{3.0f, 3.0f}, {4.0f, 4.0f}}
    };
    set.add(secondPair);
    set.remove(0);

    if (set.size() != 1 || set.at(0).source.p.x != 1.0f) {
        std::cerr << "[FAIL] FeatureLineSet remove\n";
        ++failures;
    } else {
        std::cout << "[PASS] FeatureLineSet remove\n";
    }

    // Single-line Beier-Neely coordinate transformation tests.
    const FeatureLine reference{{10.0f, 10.0f}, {30.0f, 10.0f}};
    const FeatureLine target{{20.0f, 20.0f}, {60.0f, 20.0f}};

    const glm::vec2 mappedP = WarpMath::mapOutputToInput(
        reference.p, reference, target
    );
    expectNear(mappedP.x, target.p.x, "warp maps reference P to target P (x)");
    expectNear(mappedP.y, target.p.y, "warp maps reference P to target P (y)");

    const glm::vec2 mappedQ = WarpMath::mapOutputToInput(
        reference.q, reference, target
    );
    expectNear(mappedQ.x, target.q.x, "warp maps reference Q to target Q (x)");
    expectNear(mappedQ.y, target.q.y, "warp maps reference Q to target Q (y)");

    // A point 5 pixels above the reference line maps 10 pixels above
    // the target line because the target line is twice as long.
    const glm::vec2 mappedOffset = WarpMath::mapOutputToInput(
        glm::vec2(20.0f, 5.0f), reference, target
    );
    expectNear(mappedOffset.x, 40.0f, "warp preserves relative u coordinate");
    expectNear(mappedOffset.y, 10.0f, "warp scales perpendicular v coordinate");

    const glm::vec2 identityPoint(17.0f, 31.0f);
    const glm::vec2 identityMapped = WarpMath::mapOutputToInput(
        identityPoint, reference, reference
    );
    expectNear(identityMapped.x, identityPoint.x, "identity warp x");
    expectNear(identityMapped.y, identityPoint.y, "identity warp y");

    expectThrows<std::invalid_argument>(
        [&] {
            (void)WarpMath::mapOutputToInput(
                glm::vec2(0.0f), FeatureLine{}, target
            );
        },
        "reject degenerate reference line"
    );


    // Multi-line weighted displacement tests.
    const std::vector<FeatureLinePair> noLines;
    const glm::vec2 unchanged = MultiLineWarpMath::mapOutputToInput(
        glm::vec2(12.0f, 34.0f), noLines
    );
    expectNear(unchanged.x, 12.0f, "empty multi-line warp identity x");
    expectNear(unchanged.y, 34.0f, "empty multi-line warp identity y");

    const FeatureLinePair translatedPair{
        FeatureLine{{0.0f, 0.0f}, {100.0f, 0.0f}},
        FeatureLine{{10.0f, 20.0f}, {110.0f, 20.0f}}
    };
    const std::vector<FeatureLinePair> onePair{translatedPair};

    // With one line, normalized weighted displacement must equal the
    // single-line mapping regardless of the positive weight.
    const glm::vec2 testPoint(40.0f, 15.0f);
    const glm::vec2 singleMapped = WarpMath::mapOutputToInput(
        testPoint, translatedPair.source, translatedPair.destination
    );
    const glm::vec2 multiMapped = MultiLineWarpMath::mapOutputToInput(
        testPoint, onePair
    );
    expectNear(multiMapped.x, singleMapped.x, "one-line multi warp equals single warp x");
    expectNear(multiMapped.y, singleMapped.y, "one-line multi warp equals single warp y");

    // Two identical correspondences must produce the same mapping as one.
    const std::vector<FeatureLinePair> duplicatedPairs{
        translatedPair, translatedPair
    };
    const glm::vec2 duplicatedMapped = MultiLineWarpMath::mapOutputToInput(
        testPoint, duplicatedPairs
    );
    expectNear(duplicatedMapped.x, singleMapped.x, "duplicate lines preserve x mapping");
    expectNear(duplicatedMapped.y, singleMapped.y, "duplicate lines preserve y mapping");

    // Degenerate pairs are ignored; if all pairs are degenerate, mapping is identity.
    const std::vector<FeatureLinePair> degeneratePairs{
        FeatureLinePair{FeatureLine{}, FeatureLine{}}
    };
    const glm::vec2 degenerateMapped = MultiLineWarpMath::mapOutputToInput(
        testPoint, degeneratePairs
    );
    expectNear(degenerateMapped.x, testPoint.x, "degenerate-only mapping identity x");
    expectNear(degenerateMapped.y, testPoint.y, "degenerate-only mapping identity y");

    expectThrows<std::invalid_argument>(
        [&] {
            (void)MultiLineWarpMath::mapOutputToInput(
                testPoint, onePair, -0.1f, 2.0f, 0.0f
            );
        },
        "reject negative weight parameter a"
    );

    const auto all = LineInterpolator::interpolateAll(set.lines(), 0.5f);
    if (all.size() != 1) {
        std::cerr << "[FAIL] interpolateAll count\n";
        ++failures;
    } else {
        std::cout << "[PASS] interpolateAll count\n";
    }

    std::cout << "\n";
    if (failures == 0) {
        std::cout << "All geometry tests passed.\n";
        return 0;
    }

    std::cerr << failures << " test(s) failed.\n";
    return 1;
}
