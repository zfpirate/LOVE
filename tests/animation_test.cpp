#define main rose_application_main
#include "../main.cpp"
#undef main
#include <iostream>

int main() {
    const Phrases phrases = MakePhrases();
    auto closed = std::async(std::launch::async, [&] { return CompileFrame(phrases, 3.0f, 0.0f, 3.0f); });
    auto open = std::async(std::launch::async, [&] { return CompileFrame(phrases, 18.0f, 1.0f, 18.0f); });
    const FrameGeometry a = closed.get(), b = open.get();
    if (a.segments.empty() || b.segments.empty() || a.segments.size() == b.segments.size()) return 1;
    for (const auto& segment : b.segments) {
        if (!std::isfinite(segment.a.x) || !std::isfinite(segment.a.y) ||
            !std::isfinite(segment.b.x) || !std::isfinite(segment.b.y)) return 2;
    }
    auto blue = std::async(std::launch::async, [&] { return CompileFrame(phrases, 4.0f, 0.5f, 4.0f, 0, 0); });
    auto green = std::async(std::launch::async, [&] { return CompileFrame(phrases, 4.0f, 0.5f, 4.0f, 1, 1); });
    const auto blueFrame = blue.get(), greenFrame = green.get();
    const auto hasColor = [](const FrameGeometry& frame, Color color) {
        return std::any_of(frame.segments.begin(), frame.segments.end(), [color](const Segment& segment) {
            return segment.color.r == color.r && segment.color.g == color.g && segment.color.b == color.b;
        });
    };
    if (!hasColor(blueFrame, PALETTES[0].stemLight) || !hasColor(greenFrame, PALETTES[1].stemLight)) return 3;
    std::cout << "Animation geometry passed: " << a.segments.size() << " / " << b.segments.size() << " segments\n";
    return 0;
}
