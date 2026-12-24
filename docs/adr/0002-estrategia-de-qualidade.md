
# ADR-0002 — Estratégia de qualidade de software

- Data: 2026-12-01
- Status: Aceito

## Contexto

O Cosmo é uma aplicação embarcada de execução contínua,
cuja confiabilidade depende da integração entre software,
sistema operacional e hardware.

A validação exclusivamente manual dificulta a identificação
de regressões e a reprodução de resultados.

## Decisão

Adotar uma infraestrutura automatizada de verificação
utilizando GitHub Actions.

A infraestrutura contempla:

- Compilação com GCC e Clang.
- Testes de integração com CTest.
- AddressSanitizer e UndefinedBehaviorSanitizer.
- Cobertura de código com gcovr.
- Análise estática com Cppcheck.
- Compilação cruzada de objetos ARMv6.
- Inspeção automatizada dos atributos ELF.
- Publicação de relatórios como artefatos da CI.

## Critérios de aceitação

- Aprovação de todos os testes registrados.
- Cobertura mínima de linhas do IPC: 95%.
- Cobertura mínima de ramificações do IPC: 85%.
- Ausência de diagnósticos não suprimidos na análise estática.

## Resultados experimentais iniciais

- Testes de integração: 22.
- Cobertura de linhas: 97,7%.
- Cobertura de funções: 100%.
- Cobertura de ramificações: 91,7%.

## Consequências

A infraestrutura permite identificar regressões antes
da integração de novas funcionalidades.

Entretanto, testes automatizados não substituem a
validação física dos sensores, atuadores e interfaces
de comunicação do hardware.
