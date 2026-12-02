# Origem do renderer MindOver-Recomp

- Origem imutável: `references/MindOver-Recomp`.
- Repositório: `https://github.com/Maxilure/MindOver-Recomp`.
- Commit base copiado: `0b764025cf4914678f8f273e51ab919bcf921e09`.
- Licença: GPL-3.0-or-later conforme o `LICENSE` adjacente; preservar este aviso em adaptações e redistribuições.
- Pastas copiadas para esta área experimental: `src/native/`, `src/pddi/`, `src/decomp/` e `src/effects/`.
- Unidades auxiliares compiladas diretamente da referência imutável: `system/command_ring.cpp`, `system/display_swap.cpp`, `data/{fight_tree,data_patcher}.cpp`, `world/zone_lists.cpp`, `input/{players,prompt_icons}.cpp`, `players/{more_players,menu_input,outfits,outfit_picker,outfit_previews,players_setup,who_plays}.cpp`, `options/global_options.cpp`, `ui/{font_letters,game_font,hud_scale,marquee,menu_frame_wide,scrooby}.cpp`, `language/{language,texts}.cpp`, `gameplay/reduce_motion.cpp`, `guest_memory.cpp`, `png_writer.cpp`, `debug_frame_capture.cpp` e `debug/guest_stack.cpp`. Todos continuam nas cópias licenciadas locais; não foram editados na referência.
- Nenhum arquivo do jogo, XEX, ISO, chave ou recurso proprietário foi copiado.
- A cópia é uma base local de adaptação. Qualquer modificação V21 deve ser anotada neste arquivo e separada da cópia de referência.

## Adaptações Switch registradas

- `native/native_renderer.cpp`: seleciona o CVar init-only `mindover_renderer` (padrão V21 `native`; fallback explícito `emulated`), adapta a sinalização de ownership de output a `native_switch_bridge.h` e usa os handlers PDDI existentes para suprimir apenas draws em modo `native_only`. Não altera layout de `rex::ui::Presenter`; não depende dos CVars de plugin `skip_draws`/command-ring do PC.
- `native/native_controllers_switch.cpp`: implementa o ponto de integração dos patches de jogador com o `InputSystem` libnx já criado pelo ReXGlue; a leitura de estado usa `InputSystem::GetState`, não SDL nem um segundo poller. `Start` aceita uma `PlayerAssignment` antes de iniciar o XEX. `Enabled=false` mantém os wrappers XInput do SDK como caminho de jogo.
- `native/keyboard_mouse_switch.cpp`: informa ausência de mouse/teclado no homebrew (driver nulo e consultas sem entrada); não cria estado de controle falso. Os controles físicos continuam no ReXGlue/libnx.
- `options_menu_switch.cpp`: `MoveGlassForCard` é identidade porque a apresentação Switch permanece na proporção original 16:9; não executa a transformação de glass de janela desktop ultrawide nem escreve na memória guest.
- `dummy_players_switch.cpp`: não anuncia pads de teste desktop como conectados; `DetectorKey` retorna chave vazia, deixando `prompt_icons` usar a identificação real do SDK.
- `native/switch_runtime_cvars.cpp`: fornece Cvars legadas que o fonte upstream do command ring referencia. O `vblank_native=false`/`renderer=emulated` de compatibilidade deixam o worker de ring desktop inativo; a escolha do presenter nativo é independente e pertence a `mindover_renderer`.
- `source/main.cpp`: instala a política `kbm::PlayerAssignment` sobre o `InputSystem` existente, antes de carregar/iniciar o XEX. Nenhum driver SDL é criado.
- `overlay/cott-nx/graphics/vulkan/command_processor.cpp`: ao sinal de ownership nativo, conclui a submissão de swap sem atualizar a imagem Xenos do presenter; o renderer PDDI nativo é responsável pelo output selecionado. Fallback restaura o comportamento original quando o sinal é falso.
- A curva gamma do patch upstream ReXGlue `0015-gamma-ramp-power.patch`, ausente no SDK Cott, foi adaptada como função local com a mesma fórmula (três canais de 10 bits e `pow`); não adiciona método nem altera o layout de ABI.
- `decomp/cpu_features.h`: a detecção x86 CPUID/XCR0 foi guardada para x86; AArch64 seleciona o caminho portátil bit-preservador, em vez de incluir `cpuid.h` ou presumir capacidades de CPU que a API do Switch não expõe neste alvo.
- Os alvos de função `target("fma")` nos helpers PPC foram condicionados a x86. No AArch64, o clone é compilado sem essa opção e a seleção por `CpuHasFma()` mantém o caminho portátil; não se afirma que a variante NEON tenha equivalência testada.
- `game_folder_switch.cpp` implementa apenas `UserFolder()` para photos da captura, usando o diretório de usuário compartilhado `switch/mindover-nx-boot/user`; o código desktop SDL de gerenciamento da pasta não é incluído no NRO.
- `overlay_banner_switch.cpp` substitui apenas o toast ImGui de desktop, que depende de um método ausente no `ImGuiDialog` Cott, por log estruturado. Não afeta o desenho do jogo nem liga a UI do PC ao NRO.

### Adaptação V22 — validação do singleton de jogadores

- `players/more_players.cpp` é uma cópia de adaptação do commit MindOver-Recomp `0b764025cf4914678f8f273e51ab919bcf921e09`, GPL-3.0-or-later, substituindo somente a unidade compilada diretamente da referência. O restante do arquivo continua igual ao upstream.
- Os hooks `sub_8226FD20`, `sub_8226FC88`, `sub_8226FD60` e os endereços de nome usam `players/game_object_lookup.h` antes de formar/ler campos do singleton guest `0x825B0008`. Entradas que não identificam o singleton retornam “nenhum jogador/corpo/nome” (`-1`/`0`) e não fazem acesso guest a partir de endereços baixos.
- `tests/game_object_lookup_test.cpp` compila o mesmo helper no host; nenhum dado comercial foi incluído. As cópias de referência permanecem imutáveis.

## Dependências de build do host

- GLSLang vem do SDK de terceiros já fixado dentro do checkout MindOver-Recomp, commit `f4f1d8a352ca1908943aea2ad8c54b39b4879080`.
- SPIRV-Tools vem do mesmo SDK, commit `9a49b0883b9b635689a85b5647dbfcb223268151`; SPIRV-Headers é fornecido pelo diretório irmão `thirdparty/spirv-headers`.
- As ferramentas host são compiladas no workspace V21 em `.v21-host-tools/`, fora dos repositórios de referência, em modo serial.
- O script `homebrew/boot/tools/compile_native_shaders.py` usa `glslangValidator -V --target-env vulkan1.0`, em seguida `spirv-opt -O` e `spirv-val --target-env vulkan1.0`, antes de gerar arrays C++ com escopo por shader. Os 26 shaders do renderer passaram essa sequência nesta árvore.


## Licenças e comparação de arquitetura V21
- Os textos completos da licença GPL-3.0-or-later de MindOver-Recomp e da BSD-3-Clause do SDK Cott-NX são mantidos ao lado deste overlay como `LICENSE-GPL-3.0-or-later.txt` e `LICENSE-COTT-BSD-3-Clause.txt`.
- Foi consultada a documentação pública do renderer nativo de NFSMW-NX (https://github.com/StevensND/nfsmw-nx/blob/main/docs/native-renderer.md) e do driver Mesa/NVK (https://github.com/FermataRest/nfsmw-nx/blob/main/docs/mesa.md). NFSMW usa leitura do ring Xenos e particularidades de shaders/pipelines do próprio jogo. V21 não copia essas rotinas: o renderer portado é o PDDI de Crash em MindOver-Recomp; Cott fornece presenter/device/queue/trackers Horizon.
- Os arquivos em `native/`, `pddi/`, `decomp/`, `effects/` e as unidades auxiliares licenciadas têm fonte fixada em MindOver-Recomp. Adaptadores Switch e a ponte de ownership são identificados acima. Nenhum arquivo comercial do jogo foi incluído.

