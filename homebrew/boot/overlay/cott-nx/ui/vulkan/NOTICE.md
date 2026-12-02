# Proveniência do presenter Vulkan

`vulkan_presenter.cpp` deriva de `sdk/src/ui/vulkan/vulkan_presenter.cpp` do repositório público [talesaraujo/cott-nx](https://github.com/talesaraujo/cott-nx), revisão `400ed601666a9710c83153397b393a202e3bbb42`.

A unidade deriva de `sdk/src/ui/vulkan/vulkan_presenter.cpp` na revisão Cott fixada. Seu cabeçalho BSD/Xenia foi preservado. O overlay tem alterações locais de métricas de fila/fences e de captura, além das adaptações ao runtime; `PROVENANCE.csv` registra o hash upstream e a diferença textual. O inventário não substitui uma revisão semântica nem a obrigação de disponibilizar o código-fonte correspondente quando aplicável.

Esta unidade é compilada a partir do código-fonte e substitui o `vulkan_presenter.cpp` do alvo base quando `MINDOVER_REPLACE_COTT_V26_SOURCES=ON`. Não depende do archive privado `libmom-xenos.a`.
