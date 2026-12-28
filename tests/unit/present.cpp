#include <present/pacer.hpp>
#include <present/ring.hpp>
#include <addon/config.hpp>
#include <addon/language.hpp>
#include <cstdio>
#include <random>
#include <stdexcept>

namespace {
using namespace fxfg;
void expect(bool b, const char* message) {
    if (!b) throw std::runtime_error(message);
}
struct Clock {
    Pacer pacer;
    double time = 0, reference = 0, last = -1, shown = -1, sum = 0, worst = 0;
    unsigned samples = 0;
    double tick(double delta, double m, double target, bool stable = false) {
        time += delta;
        auto list = pacer.plan(time, 2, m, target);
        if (list.empty()) return shown - last;
        if (delta > 100) reference = 0;
        reference = std::max(reference, time + 2 - list[0].content);
        for (auto& o : list) {
            expect(o.display > shown && o.content > last && o.display + 1e-6 >= time + 2, "Noncausal plan");
            double offset = o.display - o.content;
            expect(offset <= reference + 1e-6, "Slower than monotonic offset reference");
            if (stable) expect(std::abs(offset - reference) < 1e-6, "Steady delay");
            if (samples > 8 && delta <= 100) {
                double error = (o.display - shown) - (o.content - last);
                sum += error * error;
                worst = std::max(worst, std::abs(error));
                if (stable)
                    expect(std::abs(o.display - shown - (target ? 1000 / target : delta / m)) < 0.001, "Cadence");
            }
            last = o.content;
            shown = o.display;
            ++samples;
        }
        return shown - last;
    }
};
void clocks() {
    constexpr double step = 1000. / 60;
    for (double rate : {2., 3., 4., 2.5, 2.3, 90., 144., 240., 50.}) {
        Clock c;
        for (int i = 0; i < 1500; ++i)
            c.tick(step, rate, rate >= 50 ? rate : 0, true);
        expect(std::abs(c.samples - 1 - 1499 * (rate >= 50 ? rate / 60 : rate)) < 1.001, "Output count");
    }
    for (double rate : {2., 4., 144., 240.}) {
        Clock c;
        std::mt19937 rng(42);
        for (int i = 0; i < 3000; ++i)
            c.tick(step * std::uniform_real_distribution<double>(.85, 1.15)(rng), rate, rate >= 50 ? rate : 0);
        double rms = std::sqrt(c.sum / c.samples);
        printf("jitter %.0f rms %.5f worst %.5f\n", rate, rms, c.worst);
        expect(rate >= 50 ? rms <= .30 : rms <= .10 && c.worst <= 1.0, "Jitter");
    }
    for (double rate : {2., 3., 4.}) {
        for (double hiccup : {0., 50., 500.}) {
            Clock c;
            for (int i = 0; i < 100; ++i)
                c.tick(hiccup ? step : 2 * step, rate, 0);
            if (hiccup) {
                double offset = c.tick(hiccup, rate, 0);
                if (hiccup > 100) expect(std::abs(offset - 2) < 1e-6, "Stall reset");
            }
            for (int i = 1; i <= 100; ++i) {
                double offset = c.tick(step, rate, 0);
                if (i >= (hiccup == 50 ? 36 : hiccup == 0 ? 30 : 1))
                    expect(std::abs(offset - (2 + step * (1 - 1 / rate))) <= .5, "Latency recovery");
            }
            if (hiccup < 100) expect(c.reference > c.shown - c.last + 1, "Control recovered unexpectedly");
        }
    }
}
void throttle() {
    Throttle t;
    expect(t.schedule(1, 100) == 1 && t.schedule(2, 100) == 11 && t.schedule(14, 100) == 21, "Absolute schedule");
    expect(t.schedule(45, 100) == 45 && t.schedule(46, 100) == 55 && t.schedule(60, 0) == 60,
           "Skip missed deadlines");
    expect(t.limit(-1, 240, 0, 2) == 120 && t.limit(-1, 240, 3, 2) == 80 && t.limit(-1, 240, 0, 0) == 0 &&
               t.limit(-1, 240, 2, 0) == 120,
           "Automatic limit");
    // Without the automatic limit, the game's own VSync still counts.
    expect(t.limit(0, 240, 0, 4) == 0 && t.limit(0, 240, 1, 4) == 240 && t.limit(0, 240, 2, 4) == 120 &&
               t.limit(75, 240, 1, 4) == 75 && t.limit(75, 240, 0, 4) == 75 && t.limit(300, 240, 1, 4) == 240,
           "Manual limit");
}
void ring() {
    std::array<Reservation, 4> frames{};
    bool idle = true;
    auto take = [&] { return reserve(frames, [&](const Reservation&) { return idle; }); };
    for (auto& f : frames)
        expect(take() == &f && f.state == State::Writing, "Free reservation");
    expect(!take(), "Double reservation");
    frames[0].state = State::Ready;
    frames[1].state = State::InUse;
    expect(!take(), "Overwrote a frame of the engine");
    frames[2].state = State::Retired;
    idle = false;
    expect(!take(), "Overwrote a GPU read");
    idle = true;
    expect(take() == &frames[2], "Retired reservation");

    Queue<unsigned, 4> queue;
    unsigned in = 0, out = 0;
    for (int round = 0; round < 3; ++round) {
        while (queue.push(in))
            ++in;
        expect(in - out == 4 && *queue.peek(3) == out + 3 && !queue.peek(4), "Full queue");
        for (int i = 0; i < 3; ++i, ++out) {
            expect(*queue.peek() == out, "Queue order");
            queue.pop();
        }
    }
    queue.pop();
    expect(!queue.peek(), "Empty queue");
}
void config() {
    Config c;
    expect(c.limit == 0 && c.latency == 3 && c.queue == 0 && c.gpu_queue == 0 && c.quality == Quality::Standard &&
               !c.wide_motion,
           "Unexpected defaults");
    for (auto& [k, v] : c.values())
        expect(c.parse(k, v), "Default rejected");
    expect(c.parse("QueueTarget", "1") && c.parse("MaxGpuQueuedFrames", "1") && c.queue == 1 && c.gpu_queue == 1,
           "Saved queues ignored");
    expect(c.parse("QueueTarget", "0") && c.parse("MaxGpuQueuedFrames", "0") && !c.queue && !c.gpu_queue,
           "Zero queues rejected");
    expect(c.parse("Multiplier", "2.375") && c.parse("Quality", "performance") && c.parse("WideMotion", "1") &&
               c.parse("ToggleKey", "87+5") && c.parse("TargetFps", "144"),
           "Valid setting rejected");
    expect(c.quality == Quality::Performance && c.wide_motion, "Parsed quality or wide motion wrong");
    Config other;
    for (auto& [k, v] : c.values())
        expect(other.parse(k, v), "Round trip");
    expect(c.values() == other.values(), "Serialized values changed");
    for (auto& [k, v] : Config::Values{{"Quality", "ultra"},
                                       {"WideMotion", "2"},
                                       {"Multiplier", "2.0001"},
                                       {"Mode", "auto"},
                                       {"ToggleKey", "60+8"},
                                       {"SyncMode", "5"},
                                       {"TargetFps", "9"},
                                       {"Enabled", "true"},
                                       {"QueueTarget", "3"},
                                       {"BaseFpsLimit", "-1"},
                                       {"MaxGpuQueuedFrames", "4"}})
        expect(!c.parse(k, v), "Invalid setting accepted");
}
void languages() {
    auto prefers = [](PCZZWSTR list) {
        expect(SetThreadPreferredUILanguages(MUI_LANGUAGE_NAME, list, nullptr), "Cannot set the language");
        return language();
    };
    expect(prefers(L"zh-CN\0en-US\0").zh && prefers(L"zh-Hant-TW\0").zh, "Chinese expected");
    expect(!prefers(L"en-US\0zh-CN\0").zh && !prefers(L"ja-JP\0").zh, "English expected");
    expect(language("zh-CN").zh, "The choice in ReShade comes first");
    const char* reason = "Waiting for a swap chain";
    expect(Language{false}.status(reason) == reason && Language{true}.status(reason) == "正在等待交换链" &&
               Language{true}.status("Key release failed") == "内部错误：Key release failed",
           "Translation");
}
} // namespace
int main() try {
    clocks();
    throttle();
    config();
    languages();
    ring();
    puts("Presentation tests passed");
} catch (const std::exception& e) {
    puts(e.what());
    return 1;
}
