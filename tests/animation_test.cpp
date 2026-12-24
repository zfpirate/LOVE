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
    std::cout << "Animation geometry passed: " << a.segments.size() << " / " << b.segments.size() << " segments\n";
    return 0;
}
