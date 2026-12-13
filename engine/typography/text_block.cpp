#include "engine/typography/text_block.hpp"
#include "engine/graphics/primitives.hpp"

#include <algorithm>
#include <filesystem>
#include <sstream>

namespace studytomy {

namespace {

std::string FindFirstExistingFont(const std::vector<std::string>& candidates) {
    for (const auto& p : candidates) {
        if (!p.empty() && std::filesystem::exists(p)) {
            return p;
        }
    }
    return "";
}

std::vector<std::string> WrapParagraph(
    const Font& font,
    const std::string& paragraph,
    float maxWidth,
    float fontSize,
    float spacing
) {
    std::vector<std::string> lines;
    std::istringstream iss(paragraph);
    std::string word;
    std::string current;

    while (iss >> word) {
        const std::string candidate = current.empty() ? word : (current + " " + word);
        const Vector2 sz = MeasureTextEx(font, candidate.c_str(), fontSize, spacing);
        if (!current.empty() && sz.x > maxWidth) {
            lines.push_back(current);
            current = word;
        } else {
            current = candidate;
        }
    }
    if (!current.empty()) {
        lines.push_back(current);
    }
    if (lines.empty()) {
        lines.push_back("");
    }
    return lines;
}

} // namespace

FontSet LoadEngineFonts(const std::string& regularPath, const std::string& boldPath, int baseSize) {
    FontSet fs;
    const std::string reg = FindFirstExistingFont({
        regularPath,
        "assets/fonts/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf"
    });
    const std::string bld = FindFirstExistingFont({
        boldPath,
        "assets/fonts/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "C:/Windows/Fonts/segoeuib.ttf"
    });

    std::vector<int> codepoints;
    for (int cp = 32; cp <= 255; ++cp) {
        codepoints.push_back(cp);
    }
    // Common punctuation, math & science symbols (en-dash, em-dash, bullet, arrows, subscripts)
    const int extraCodepoints[] = {
        0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D,
        0x2022, 0x2026, 0x2190, 0x2192, 0x2194, 0x2212,
        0x03C0, 0x2248, 0x2260, 0x2264, 0x2265, 0x2080, 0x2081, 0x2082
    };
    for (int cp : extraCodepoints) {
        codepoints.push_back(cp);
    }
    const int cpCount = static_cast<int>(codepoints.size());

    if (!reg.empty()) {
        fs.regular = LoadFontEx(reg.c_str(), baseSize, codepoints.data(), cpCount);
        if (fs.regular.texture.id != 0) {
            SetTextureFilter(fs.regular.texture, TEXTURE_FILTER_BILINEAR);
            fs.regularLoaded = true;
        }
    }
    if (!fs.regularLoaded) {
        fs.regular = GetFontDefault();
    }

    if (!bld.empty()) {
        fs.bold = LoadFontEx(bld.c_str(), baseSize, codepoints.data(), cpCount);
        if (fs.bold.texture.id != 0) {
            SetTextureFilter(fs.bold.texture, TEXTURE_FILTER_BILINEAR);
            fs.boldLoaded = true;
        }
    }
    if (!fs.boldLoaded) {
        fs.bold = fs.regular;
    }

    return fs;
}

void UnloadEngineFonts(FontSet& fonts) {
    if (fonts.boldLoaded && fonts.bold.texture.id != fonts.regular.texture.id) {
        UnloadFont(fonts.bold);
    }
    if (fonts.regularLoaded) {
        UnloadFont(fonts.regular);
    }
    fonts.regularLoaded = false;
    fonts.boldLoaded = false;
}

Vector2 MeasureEngineText(const Font& font, const std::string& text, float fontSize, float spacing) {
    return MeasureTextEx(font, text.c_str(), fontSize, spacing);
}

void DrawAlignedText(
    const Font& font,
    const std::string& text,
    Rectangle bounds,
    float fontSize,
    Rgba color,
    TextAlign align,
    float spacing
) {
    const Vector2 sz = MeasureTextEx(font, text.c_str(), fontSize, spacing);
    float x = bounds.x;
    if (align == TextAlign::Center) {
        x = bounds.x + (bounds.width - sz.x) * 0.5f;
    } else if (align == TextAlign::Right) {
        x = bounds.x + (bounds.width - sz.x);
    }
    DrawTextEx(font, text.c_str(), Vector2{x, bounds.y}, fontSize, spacing, ToRaylibColor(color));
}

float DrawWrappedText(
    const Font& font,
    const std::string& text,
    Rectangle bounds,
    float fontSize,
    float lineHeightRatio,
    Rgba color,
    TextAlign align,
    float spacing
) {
    std::vector<std::string> allLines;
    std::istringstream paraStream(text);
    std::string paragraph;
    while (std::getline(paraStream, paragraph, '\n')) {
        auto wrapped = WrapParagraph(font, paragraph, bounds.width, fontSize, spacing);
        allLines.insert(allLines.end(), wrapped.begin(), wrapped.end());
    }

    const float lineStep = fontSize * lineHeightRatio;
    float y = bounds.y;
    for (const auto& line : allLines) {
        if (y + fontSize > bounds.y + bounds.height + 4.0f) {
            break;
        }
        DrawAlignedText(font, line, Rectangle{bounds.x, y, bounds.width, lineStep}, fontSize, color, align, spacing);
        y += lineStep;
    }
    return y - bounds.y;
}

} // namespace studytomy
