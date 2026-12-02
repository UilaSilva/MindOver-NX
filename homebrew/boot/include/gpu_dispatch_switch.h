#pragma once

namespace rex::graphics {
class GraphicsSystem;
}

namespace mindover::boot {

// Instala a implementação Vulkan enquanto o Runtime estiver vivo.
void SetGraphicsSystem(rex::graphics::GraphicsSystem* graphics);

}  // namespace mindover::boot
