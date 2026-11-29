#include "features/FeatureLineJsonExporter.h"

#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace morph {
namespace {
void writeLine(std::ostream& out, const FeatureLine& line) {
    out << "{\"p\":[" << line.p.x << ',' << line.p.y
        << "],\"q\":[" << line.q.x << ',' << line.q.y << "]}";
}
void writeEscaped(std::ostream& out, const std::string& value) {
    out << '"';
    for (unsigned char c : value) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) out << "\\u" << std::hex << std::setw(4)
                                  << std::setfill('0') << static_cast<int>(c)
                                  << std::dec << std::setfill(' ');
                else out << static_cast<char>(c);
        }
    }
    out << '"';
}
}
void FeatureLineJsonExporter::save(const std::string& path, const FeatureLineSet& pairs,
                                   int imageAWidth, int imageAHeight,
                                   int imageBWidth, int imageBHeight,
                                   const std::string& imageAPath,
                                   const std::string& imageBPath) {
    if (pairs.empty()) throw std::runtime_error("There are no feature-line pairs to export");
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Cannot create feature-line JSON: " + path);
    out << std::setprecision(9);
    out << "{\n  \"format\": \"feature-morphing-feature-lines\",\n"
        << "  \"version\": 1,\n"
        << "  \"coordinate_system\": \"image_pixels_top_left_origin\",\n"
        << "  \"image_a\": {\"path\": ";
    writeEscaped(out, imageAPath);
    out << ", \"width\": " << imageAWidth << ", \"height\": " << imageAHeight << "},\n"
        << "  \"image_b\": {\"path\": ";
    writeEscaped(out, imageBPath);
    out << ", \"width\": " << imageBWidth << ", \"height\": " << imageBHeight << "},\n"
        << "  \"feature_line_pairs\": [\n";
    for (std::size_t i = 0; i < pairs.size(); ++i) {
        const auto& pair = pairs.at(i);
        out << "    {\"id\": " << i << ", \"source\": ";
        writeLine(out, pair.source);
        out << ", \"destination\": ";
        writeLine(out, pair.destination);
        out << "}" << (i + 1 == pairs.size() ? "\n" : ",\n");
    }
    out << "  ]\n}\n";
    if (!out.good()) throw std::runtime_error("Failed while writing feature-line JSON: " + path);
}
} // namespace morph
