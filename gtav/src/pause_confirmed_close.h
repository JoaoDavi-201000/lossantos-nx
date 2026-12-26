#pragma once

namespace gtav::pause {
enum class CloseResult { Ignored, WriteFailed, Unavailable, Queued };
class ConfirmedClose {
 public:
  bool pending() const { return pending_; }
  bool queued() const { return queued_; }
  void Ask() { if (!queued_) pending_=true; }
  void Cancel() { pending_=false; }
  void Reset() { pending_=queued_=false; }

  template<class Save, class Request>
  CloseResult Confirm(Save save, Request request) {
    if (!pending_ || queued_) return CloseResult::Ignored;
    pending_=false;
    if (!save()) return CloseResult::WriteFailed;
    if (!request || !request()) return CloseResult::Unavailable;
    queued_=true;
    return CloseResult::Queued;
  }
 private:
  bool pending_=false;
  bool queued_=false;
};
}  // namespace gtav::pause
