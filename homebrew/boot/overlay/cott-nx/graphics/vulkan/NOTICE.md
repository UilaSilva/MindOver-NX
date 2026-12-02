# Proveniência do overlay Xenos/Vulkan do Cott-NX

Os arquivos deste diretório derivam das unidades correspondentes em `sdk/src/graphics/vulkan/` do repositório público [talesaraujo/cott-nx](https://github.com/talesaraujo/cott-nx), revisão `400ed601666a9710c83153397b393a202e3bbb42`.

O SDK fixa BSD-3-Clause em `sdk/LICENSE`; os cabeçalhos Xenia aplicáveis foram mantidos. Estes arquivos **não são cópias inalteradas**. O overlay contém adaptações ao runtime ReXGlue/Horizon e alterações locais em memória guest, processamento de comandos, command buffers, render targets, métricas de fila/apresentação e políticas experimentais. Por exemplo, há alterações de política de fence e reutilização de clear, mas elas não representam a totalidade das diferenças. Consulte os caminhos, hashes upstream e contagens de linhas divergentes em `PROVENANCE.csv` e faça revisão semântica do diff antes de redistribuir.

O backend base agora é compilado diretamente das fontes pinadas do SDK Cott-NX por `homebrew/xenos-nx/CMakeLists.txt`. No perfil de boot, essa configuração exclui as unidades originais de `command_processor`, `render_target_cache` e `deferred_command_buffer`; a configuração também exclui `vulkan_instance` e `vulkan_presenter` do presenter base. Os overlays e o presenter MindOver-NX são compilados como alvos separados. O build público deixa de copiar `third_party/mom-xenos-nvk/libmom-xenos.a`.

`include/v17_fence_policy.h` e o teste correspondente são código original do MindOver-NX.

Os overlays preservam os cabeçalhos de copyright/licença aplicáveis e identificam a base derivada. As notas não são um diff exaustivo; consulte `PROVENANCE.csv` e compare o código integral antes de redistribuir. O archive de referência permanece fora do pacote público.
