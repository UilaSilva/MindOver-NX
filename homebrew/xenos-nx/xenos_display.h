#pragma once
#include <memory>
#include <rex/runtime.h>
#include <rex/ui/window.h>
#include <rex/ui/windowed_app_context_switch.h>

namespace mindover {
class XenosDisplay {
 public:
  // UI thread; the context must outlive the runtime.
  bool Configure(rex::Runtime& runtime, rex::RuntimeConfig& config);
  // After Runtime::Setup and before resuming the guest.
  bool Open(rex::Runtime& runtime);
  void Detach();
  rex::ui::SwitchWindowedAppContext& context() { return context_; }
 private:
  rex::ui::SwitchWindowedAppContext context_;
  std::unique_ptr<rex::ui::Window> window_;
};
}
