#pragma once
#include <cstdint>

namespace mindover::boot {

// Inicializacao incremental da infraestrutura deko3d (device, fila, memoria de comandos)
// sem assumir o NWindow padrao enquanto o console de texto diagnostico estiver ativo.
bool PddiDekoInit();
void PddiDekoOnSwap(uint64_t swap_index);
void PddiDekoShutdown();
bool PddiDekoReady();
uint64_t PddiDekoSubmittedFences();

}  // namespace mindover::boot
