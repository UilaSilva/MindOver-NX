#pragma once

// Correcao de compatibilidade GCC para codigo gerado pelo ReXGlue v0.10.0.
// Origem do fix: references/cott-nx/sdk/resources/templates/codegen/pch_h.inja
// GCC descarta atributos colocados antes de `extern "C"`; colocar depois do
// declarador garante a emissao correta do alias fraco para __imp__<nome>.
#if defined(__GNUC__) && !defined(__clang__)
#ifndef DEFINE_REX_FUNC
#define DEFINE_REX_FUNC(name)                                       \
  extern "C" void name(PPCContext& __restrict ctx, uint8_t* base)   \
      __attribute__((alias("__imp__" #name), weak, noinline));      \
  extern "C" void __imp__##name(PPCContext& __restrict ctx, uint8_t* base)
#endif
#endif
