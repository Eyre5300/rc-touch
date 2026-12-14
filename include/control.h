#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace rc {
constexpr size_t MAX_COMMAND = 256, MAX_STEPS = 50;
constexpr uint32_t MAX_DELAY = 65535000;
struct Step { uint8_t channel; char action; uint32_t low, high; };
struct Program { Step steps[MAX_STEPS]; uint16_t repeat = 0; uint8_t count = 0; bool stop = false; };

inline int hex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
inline bool number(const char* a, const char* b, unsigned base, uint32_t limit, uint32_t& value) {
  value = 0;
  if (a == b) return false;
  for (; a != b; ++a) {
    int d = hex(*a);
    if (d < 0 || unsigned(d) >= base || value > (limit - unsigned(d)) / base) return false;
    value = value * base + d;
  }
  return true;
}
// LAN v1 deliberately defines repeat as DECIMAL; delays and channels remain hex.
inline const char* parse(const char* command, Program& out) {
  out = Program{};
  if (!command) return "missing_cmd";
  size_t len = strlen(command);
  if (len > MAX_COMMAND) return "command_too_long";
  if (!strcmp(command, "NOW__0")) { out.stop = true; return nullptr; }
  if (strncmp(command, "NOW_", 4)) return "expected_NOW_prefix";
  const char *end = command + len, *tail = strrchr(command, '_');
  if (!tail || tail <= command + 4) return "missing_steps";
  uint32_t repeats;
  if (!number(tail + 1, end, 10, 65535, repeats) || repeats == 0) return "repeat_must_be_decimal_1_to_65535";
  out.repeat = uint16_t(repeats);
  const char* p = command + 4;
  while (p < tail) {
    const char* next = p;
    while (next < tail && *next != ',') ++next;
    if (next - p < 4 || out.count == MAX_STEPS) return "invalid_step";
    int ch = hex(*p);
    if (ch < 0) return "invalid_channel";
    char action = p[1];
    if (!strchr("SDLUNPQ", action)) return "unsupported_action";
    if ((action == 'U' || action == 'N') && ch > 11) return "swipe_requires_five_channels_base_0_to_11";
    const char *dash = p + 2;
    while (dash < next && *dash != '-') ++dash;
    uint32_t low, high;
    if (!number(p + 2, dash, 16, MAX_DELAY, low)) return "invalid_delay";
    high = low;
    if (dash < next && (!number(dash + 1, next, 16, MAX_DELAY, high) || high < low)) return "invalid_delay_range";
    out.steps[out.count++] = {uint8_t(ch), action, low, high};
    if (next == tail) break;
    p = next + 1;
    if (p == tail) return "empty_step";
  }
  return nullptr;
}

enum class State { Idle, Running, Completed, Cancelled };
inline const char* stateName(State s) {
  switch(s) {
    case State::Running: return "running";
    case State::Completed: return "completed";
    case State::Cancelled: return "cancelled";
    default: return "idle";
  }
}
class Engine {
 public:
  using MaskFn = void (*)(uint16_t);
  using PowerFn = void (*)(bool);
  using RandomFn = uint32_t (*)();
  Engine(MaskFn m, PowerFn p, RandomFn r): maskFn(m), powerFn(p), randomFn(r) {}
  State state = State::Idle;
  uint16_t mask = 0, completedLoops = 0;
  uint8_t stepIndex = 0;
  bool power = true;
  const char* reason = "";
  bool running() const { return state == State::Running; }
  void start(const Program& p, uint32_t now) {
    program = p; completedLoops = 0; stepIndex = 0;
    reason = ""; state = State::Running; startStep(now);
  }
  void cancel(const char* why) {
    setMask(0);
    if (running()) { state = State::Cancelled; reason = why; }
  }
  void tick(uint32_t now) {
    if (!running() || int32_t(now - deadline) < 0) return;
    // Never catch up by squeezing multiple output pulses into a single tick.
    if (phase < phaseCount) { applyPhase(now); return; }
    if (!inGap) {
      inGap = true;
      // Positive values retain the original inter-step timing. Zero
      // advances once, without a busy loop or a same-tick catch-up burst.
      if (chosenDelay) {
        deadline = now + chosenDelay + (swipe ? 1000 : 0);
        return;
      }
    }
    if (++stepIndex == program.count) {
      stepIndex = 0;
      if (++completedLoops == program.repeat) { setMask(0); state = State::Completed; return; }
    }
    startStep(now);
  }
 private:
  Program program{};
  MaskFn maskFn; PowerFn powerFn; RandomFn randomFn;
  uint32_t deadline = 0;
  uint8_t phase = 0, phaseCount = 0;
  bool inGap = false, swipe = false;
  uint32_t durations[10]{}, chosenDelay = 0;
  void setMask(uint16_t value) { mask = value; maskFn(value); }
  void applyPhase(uint32_t now) {
    const Step& s = program.steps[stepIndex];
    // 20251208.10 callback 0x402039ac: five adjacent contacts overlap,
    // then release in order. U ascends from base, N descends from base+4.
    static const uint8_t up[10] = {1,3,2,6,4,12,8,24,16,0};
    static const uint8_t down[10] = {16,24,8,12,4,6,2,3,1,0};
    setMask(swipe ? uint16_t((s.action == 'U' ? up[phase] : down[phase]) << s.channel)
                  : (phase & 1) ? 0 : uint16_t(1u << s.channel));
    deadline = now + durations[phase++];
  }
  void startStep(uint32_t now) {
    phase = 0; inGap = false;
    const Step& s = program.steps[stepIndex];
    char action = s.action;
    chosenDelay = s.low + (s.high == s.low ? 0 : randomFn() % (s.high - s.low + 1));
    swipe = action == 'U' || action == 'N';
    if (action == 'P' || action == 'Q') {
      setMask(0); power = action == 'Q'; powerFn(power); phaseCount = 0; deadline = now + 50;
    } else if (swipe) {
      phaseCount = 10;
      // A zero wait selects the default physical contact interval.
      for(auto& duration : durations) duration = chosenDelay ? chosenDelay : 30;
      applyPhase(now);
    } else {
      phaseCount = action == 'D' ? 4 : 2;
      durations[0] = action == 'L' ? 1000 : action == 'D' ? 85 : 100;
      durations[1] = action == 'D' ? 220 : 100;
      durations[2] = 70; durations[3] = 100;
      applyPhase(now);
    }
  }
};
} // namespace rc
