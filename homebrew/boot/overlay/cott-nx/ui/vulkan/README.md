# Overlay V26 do presenter Vulkan

Este arquivo `vulkan_presenter.cpp` é uma cópia de trabalho do presenter presente em `references/cott-nx/sdk/src/ui/vulkan/vulkan_presenter.cpp`, Cott-NX commit `400ed601666a9710c83153397b393a202e3bbb42`. A cópia de referência não foi modificada. Baseline do arquivo original: SHA-256 `2B9442607CB9566EA18E85C95914F2444C49D7F5C1E51A57DDC6B690B82C003C`.

Licença: BSD-3-Clause do SDK Cott-NX, com trechos derivados de Xenia sob os avisos BSD correspondentes. `homebrew/boot/evidencias/v26/THIRD_PARTY_NOTICES.txt` acompanha o NRO e reproduz o aviso integral do SDK. Mantenha os avisos de copyright e licença em cópias e redistribuições.

Alterações locais V26: decomposição de tempos de parede no refresh/submissão/present; métricas agregadas de espera/posse da fila, separadas por operação/thread; e uso reversível da política de selagem lazy para evitar submits vazios por refresh. As fences e esperas necessárias para aposentadoria/destruição de imagens e swapchains foram mantidas. A mudança não foi validada ainda em hardware OLED.

Fonte Vulkan: a fila continua usando a sincronização externa requerida pela API. Não remova a aquisição do lock da fila como otimização.

