#pragma once

namespace gtav::pause {
// App/UI-thread coordinator. The adapter owns the black transition and runtime
// lifetime; no Home Menu, applet exit, NSP or loader-return calls are made here.
enum class ReloadPhase { Idle, BlackScreen, Stopping, Reloading, Failed };
enum class DrainResult { Waiting, Quiescent, Unsafe };
struct ReloadOps {
  bool (*can_restart)() = nullptr;  // Must disallow an active save/mission write.
  bool (*show_black)() = nullptr;
  bool (*begin_stop)() = nullptr;
  DrainResult (*poll_stop)() = nullptr; // Quiescent only after all title-owned workers stop.
  bool (*start_saved_profile)() = nullptr;
  void (*finish_black)(bool success) = nullptr;
};
class ReloadSession {
 public:
  ReloadPhase phase() const { return phase_; }
  bool Request(const ReloadOps& ops) {
    if (phase_ != ReloadPhase::Idle || !ops.can_restart || !ops.show_black ||
        !ops.begin_stop || !ops.poll_stop || !ops.start_saved_profile ||
        !ops.finish_black || !ops.can_restart() || !ops.show_black()) return false;
    ops_ = ops;
    phase_ = ReloadPhase::BlackScreen;
    return true;
  }
  void Tick() {
    if (phase_ == ReloadPhase::BlackScreen) {
      if (!ops_.begin_stop()) return Finish(false);
      phase_ = ReloadPhase::Stopping;
    } else if (phase_ == ReloadPhase::Stopping) {
      switch (ops_.poll_stop()) {
        case DrainResult::Waiting: return;
        case DrainResult::Unsafe: return Finish(false);
        case DrainResult::Quiescent: phase_ = ReloadPhase::Reloading; return;
      }
    } else if (phase_ == ReloadPhase::Reloading) {
      Finish(ops_.start_saved_profile());
    }
  }
 private:
  void Finish(bool success) {
    phase_ = success ? ReloadPhase::Idle : ReloadPhase::Failed;
    ops_.finish_black(success);
  }
  ReloadOps ops_{};
  ReloadPhase phase_ = ReloadPhase::Idle;
};
}
