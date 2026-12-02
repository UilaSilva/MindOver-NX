#include "xenos_display.h"
#include <rex/graphics/vulkan/graphics_system.h>
#include <rex/system/interfaces/graphics.h>

namespace mindover {
bool XenosDisplay::Configure(rex::Runtime& runtime, rex::RuntimeConfig& config) {
  if (!context_.Initialize()) return false;
  runtime.set_app_context(&context_);
  config.graphics = std::make_unique<rex::graphics::vulkan::VulkanGraphicsSystem>();
  return true;
}
bool XenosDisplay::Open(rex::Runtime& runtime) {
  auto* graphics = runtime.graphics_system();
  if (!graphics || !graphics->presenter()) return false;
  auto window = rex::ui::Window::Create(context_, "MindOver-NX", 1280, 720);
  if (!window || !window->Open()) return false;
  window->SetPresenter(graphics->presenter());
  window_ = std::move(window);
  return true;
}
void XenosDisplay::Detach() {
  if (window_) window_->SetPresenter(nullptr);
  window_.reset();
}
}
