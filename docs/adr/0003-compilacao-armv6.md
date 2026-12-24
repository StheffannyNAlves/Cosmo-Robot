
# ADR-0003 — Compilação cruzada para ARMv6

- Data: 2026-12-01
- Status: Aceito parcialmente

## Contexto

A plataforma-alvo do Cosmo é a Raspberry Pi Zero W,
equipada com um processador ARM1176JZF-S.

A toolchain arm-linux-gnueabihf disponível no Ubuntu
permite gerar código ARMv6, porém suas bibliotecas
convencionais apresentam requisitos ARMv7 e VFPv3.

## Decisão

Separar temporariamente as etapas de compilação e linkagem.

Utilizar uma toolchain CMake configurada com:

    -mcpu=arm1176jzf-s
    -marm
    -mfpu=vfp
    -mfloat-abi=hard

A opção COMPILE_ONLY permite gerar arquivos objeto
sem realizar a linkagem do executável.

## Evidências experimentais

Todos os quatro módulos apresentaram:

- ELF32.
- ARMv6KZ.
- VFPv2.
- ABI hard-float.

A inspeção das bibliotecas libc, libgcc_s, crt1 e Scrt1
identificou atributos ARMv7 incompatíveis com os
requisitos mínimos do hardware-alvo.

## Comparação dos níveis de otimização

Experimento realizado com GCC 15.2.0.

Soma das categorias text, data e bss dos objetos:

| Otimização | Tamanho (bytes) |
|------------|-----------------|
| -O0        | 12941           |
| -O2        | 9867            |
| -O3        | 12057           |
| -Os        | 8253            |

Os resultados representam tamanho dos objetos, não
consumo total de RAM nem desempenho em execução.

## Limitações

A compilação dos objetos não garante a compatibilidade
integral do executável final.

Permanecem pendentes:

- Configuração de bibliotecas e sysroot compatíveis.
- Validação da linkagem.
- Execução no hardware.
- Comparação de desempenho entre otimizações.
