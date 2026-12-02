# MindOver-NX

### Crash: Mind Over Mutant — port nativo para Nintendo Switch

![Versão](https://img.shields.io/badge/vers%C3%A3o-1.0.0-blue) ![Plataforma](https://img.shields.io/badge/plataforma-Nintendo%20Switch-red) ![Arquitetura](https://img.shields.io/badge/arquitetura-ARM64-informational) ![Gráficos](https://img.shields.io/badge/gr%C3%A1ficos-Vulkan-7c4dff)

[English](README.md) · [Português brasileiro](README-PT-BR.md)

> **Cópia privada para revisão.** Este repositório é privado e não é uma release para usuários finais. Não contém arquivos do jogo nem NRO. Alguns arquivos-fonte e patches do Mesa foram retidos porque a origem ou os termos de redistribuição ainda não estão documentados. Não torne este repositório público nem o apresente como uma compilação reproduzível.

---

## Navegação

- [Sobre](#sobre)
- [Recursos](#recursos)
- [Estado do desenvolvimento](#estado-do-desenvolvimento)
- [Download e execução](#download-e-execução)
- [Requisitos do sistema](#requisitos-do-sistema)
- [Compatibilidade do jogo](#compatibilidade-do-jogo)
- [Instalação](#instalação)
- [Desempenho](#desempenho)
- [Controles](#controles)
- [Problemas conhecidos](#problemas-conhecidos)
- [Solução de problemas](#solução-de-problemas)
- [Compilar a partir do código-fonte](#compilar-a-partir-do-código-fonte)
- [Relatar um bug](#relatar-um-bug)
- [Créditos](#créditos)
- [Licença](#licença)
- [Aviso legal](#aviso-legal)

---

## Sobre

MindOver-NX é um port homebrew não oficial ARM64 do jogo de Xbox 360 *Crash: Mind Over Mutant*. A arquitetura combina recompilação estática, um renderer PDDI/Vulkan específico do jogo e serviços do Horizon do Nintendo Switch. Não é um emulador tradicional.

## Recursos

O proprietário relata que a versão privada 1.0.0 oferece:

- Execução ARM64 nativa no Nintendo Switch.
- Renderer Vulkan específico do jogo.
- Entrada de controles do Switch, áudio, salvar/carregar e possessão de mutantes nas áreas de gameplay testadas.
- Caminho de compatibilidade para as pastas existentes `switch/mindover-nx-boot/` de jogo e saves.

Esses resultados são relatos do proprietário, não uma validação independente da campanha completa.

## Estado do desenvolvimento

O proprietário relata que a versão 1.0.0 chegou ao menu original e executou gameplay em um Switch OLED real. O desenvolvimento principal do jogo foi encerrado.

Este repositório GitHub é uma **cópia privada e selecionada para revisão**, não uma release completa do código-fonte. Uma compilação limpa a partir deste repositório não foi demonstrada. O README e a documentação não afirmam que o subconjunto incluído basta para compilar ou executar o jogo.

## Download e execução

Não há NRO nem download pronto para jogar aqui. O NRO privado contém código gerado a partir de um executável comercial e não está incluído. Não peça nem compartilhe ISO, XEX, RCF, código gerado, saves ou NRO compilado privadamente pelas GitHub Issues.

Uma compilação futura deverá usar uma cópia legal do jogo do próprio usuário e dependências públicas com licenças verificadas. O subconjunto público atualmente documentado ainda não basta para produzir essa compilação.

## Requisitos do sistema

Para a versão privada testada, o proprietário relata um Nintendo Switch OLED compatível com homebrew e um PC de desenvolvimento Windows x64 com devkitPro/devkitA64, libnx, CMake, Ninja e Python. São observações, não requisitos mínimos verificados. Um ambiente completo de compilação pública não foi validado.

## Compatibilidade do jogo

Somente o seguinte executável de Xbox 360 foi conferido durante o desenvolvimento:

| Campo | Valor verificado |
| --- | --- |
| Jogo | *Crash: Mind Over Mutant* — Xbox 360 |
| Title ID | `565507FA` |
| Media ID | `62E15E8E` |
| Versão do XEX | `0.0.0.1` |
| Tamanho de `default.xex` | `6.004.736` bytes |
| SHA-256 de `default.xex` | `1D61E3502C945F5742A94F439E1BC4A95CCCA978EE7058D9CAC9224D3CEC8F9D` |
| SHA-256 da ISO usada pelo proprietário | `11D0B15FE08057D763A0E90857DE0DEB96BA15432F5345AEA53FDE4668500FAD` |

A região USA/Europa da ISO foi inferida pelo nome do arquivo e não foi confirmada internamente. Outras versões e atualizações não foram testadas. Nenhuma imagem ou executável do jogo é hospedado aqui.

## Instalação

**Este repositório não fornece um NRO instalável.** Não substitua uma instalação existente por arquivos deste repositório.

Se você já possui um NRO equivalente de uma fonte que está autorizado a usar, a nova estrutura reconhecida pelo port é:

```text
SD:/switch/mindover-nx/
├── crash.nro
├── mindover-nx.toml        (configuração opcional)
├── game/
│   ├── default.xex
│   └── arquivos .rcf necessários da sua cópia
├── user/                   (saves/dados do usuário)
└── cache/
```

Em uma instalação existente, o código tem um caminho de compatibilidade para `SD:/switch/mindover-nx-boot/`. Mantenha `game/`, `user/`, `cache/` e `mindover-nx.toml` existentes no lugar. **Não copie nem duplique a pasta do jogo** só para experimentar outro NRO: os dados ocupam vários gigabytes e o caminho legado foi mantido de propósito.

O verificador local usado no desenvolvimento conferiu estes 13 nomes RCF na raiz do disco extraído pelo usuário: `default.rcf`, `movie1.rcf`, `movie2.rcf`, `danish.rcf`, `dutch.rcf`, `english.rcf`, `finnish.rcf`, `french.rcf`, `german.rcf`, `italian.rcf`, `norway.rcf`, `spanish.rcf` e `swedish.rcf`. Eles não estão incluídos aqui. Extraia localmente somente sua própria cópia legal; nunca baixe esses arquivos de outra pessoa.

Para copiar por USB, o método padrão do proprietário é DBI → **Run MTP responder** → Explorador de Arquivos do Windows → **Este Computador → Switch → 1: SD Card**. Copie somente o NRO autorizado e seus próprios arquivos para a pasta do projeto. Ao terminar, encerre o MTP no DBI. Não use as funções de instalação SD/NAND do DBI para esta transferência.

Abra pelo Homebrew Menu. Segurar **R** ao abrir um jogo instalado pode entrar em modo aplicativo e liberar mais memória homebrew do que o modo Álbum. Um forwarder opcional para o menu HOME funcionou para o proprietário; usar o nome simples `crash.nro` e desativar captura de tela/vídeo foram possíveis ajustes de solução de problemas, não requisitos universais.

## Desempenho

O proprietário relata boa fluidez nas cenas testadas com overclock e pequenas travadas em determinados efeitos de derrota de inimigos nos clocks originais. Não há pacote de benchmarks publicado. Não se afirma 30 FPS estáveis durante a campanha, nem 60 FPS.

## Controles

O proprietário relata que a entrada por controles do Switch funcionou no gameplay testado. Este repositório não contém um mapa completo de botões verificado independentemente; siga as indicações exibidas pelo jogo.

## Problemas conhecidos

- Esta cópia privada de revisão está incompleta e não deve ser tratada como compilação reproduzível.
- Um SDK Mesa/NVK Horizon correspondente e ferramentas host de shaders não estão empacotados.
- Vinte e um arquivos com origem não mapeada e dois patches do Mesa com procedência/licença pendentes foram retidos desta cópia.
- Não há NRO para baixar e nenhuma release pública foi criada.
- Somente uma identidade de XEX foi verificada; outras regiões/atualizações e a campanha completa não foram confirmadas.
- Não há alegação de 30 FPS estáveis nem de 60 FPS.

Consulte [KNOWN_ISSUES.md](KNOWN_ISSUES.md) e [PUBLICATION-SCOPE.md](PUBLICATION-SCOPE.md).

## Solução de problemas

1. **Não há NRO no repositório:** é esperado; nenhum executável foi autorizado para distribuição aqui.
2. **Os saves existentes não aparecem:** mantenha `switch/mindover-nx-boot/user/` e o `mindover-nx.toml` originais; não os mova nem duplique.
3. **O Álbum oferece pouca memória:** experimente abrir o Homebrew Menu em modo aplicativo segurando **R** ao iniciar um jogo instalado.
4. **O forwarder não inicia:** a configuração do proprietário funcionou usando o nome simples `crash.nro` e desativando captura de tela/vídeo. Isso não foi confirmado como solução universal.
5. **Relatar um problema:** use o [formulário de bug](.github/ISSUE_TEMPLATE/bug_report.yml), remova caminhos pessoais dos logs e nunca anexe arquivos do jogo ou código gerado.

## Compilar a partir do código-fonte

Este repositório contém anotações de build, mas esta cópia selecionada **não compila de forma independente**. O teste privado recente usou Mesa/NVK local e ferramentas de shader que não estão incluídas; os dois patches Mesa e os 21 arquivos sem origem mapeada também foram retidos. Nenhuma compilação Mesa/NVK foi feita nesta tarefa de publicação e não se afirma que exista um build limpo deste GitHub.

Veja [BUILD.md](BUILD.md) para versões de ferramentas, revisões upstream e bloqueios exatos. O CLI ReXGlue deve ser usado somente com uma cópia do jogo mantida localmente por seu proprietário; o C++ gerado nunca pode ser incluído em commits ou uploads.

## Relatar um bug

Use o [formulário de bug do GitHub](.github/ISSUE_TEMPLATE/bug_report.yml). Inclua versão do port, modelo do Switch, modo portátil/dock, uso de overclock, local da campanha, passos para reproduzir e logs sanitizados, se disponíveis. Não anexe credenciais, dados pessoais de conta, ISO/XEX/RCF, saves ou saída da recompilação.

## Créditos

- [MindOver-Recomp](https://github.com/Maxilure/MindOver-Recomp) — referência de recompilação e renderer nativo; os arquivos GPL-3.0-or-later incluídos são identificados nos avisos.
- [cott-nx](https://github.com/talesaraujo/cott-nx) e [Xenia](https://github.com/xenia-project/xenia) — código de plataforma Switch e avisos BSD onde aplicáveis.
- [ReXGlue](https://github.com/rexglue/rexglue-sdk) — runtime/ferramentas de recompilação.
- [Mesa](https://gitlab.freedesktop.org/mesa/mesa), [Nouveau](https://nouveau.freedesktop.org/), [libnx](https://github.com/switchbrew/libnx) e [devkitPro](https://devkitpro.org/) — infraestrutura gráfica e homebrew.

Consulte [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) para as revisões e avisos incluídos. Créditos não implicam endosso.

## Licença

Este é um repositório de licenças mistas. Não existe uma **licença global** na raiz. Os arquivos derivados de MindOver-Recomp incluídos seguem os termos upstream GPL-3.0-or-later; os arquivos derivados do SDK cott-nx incluídos mantêm os avisos BSD-3-Clause aplicáveis. Os arquivos locais do projeto não recebem uma licença pública nesta cópia privada de revisão. Consulte [LICENSES.md](LICENSES.md) e preserve os avisos por componente.

## Aviso legal

MindOver-NX é um projeto comunitário não oficial e não tem afiliação, aprovação ou patrocínio da Activision, Nintendo, Microsoft ou dos titulares dos direitos de Crash Bandicoot. Marcas e direitos autorais do jogo pertencem a seus respectivos titulares. Use somente arquivos de jogo que você tenha direito legal de usar na sua jurisdição.
