
# ADR-0001 — Comunicação entre processos

- Data: 2026-12-01
- Status: Aceito

## Contexto

O Cosmo necessita de um mecanismo de comunicação entre
processos locais, permitindo que módulos independentes
enviem comandos ao controlador de expressões e animações.

A plataforma-alvo possui recursos computacionais limitados,
sendo necessário minimizar dependências e complexidade.

## Alternativas consideradas

- Comunicação por entrada padrão (stdin).
- Named pipes (FIFO).
- Unix Domain Sockets com SOCK_STREAM.
- Unix Domain Sockets com SOCK_DGRAM.
- Comunicação TCP/IP local.

## Decisão

Utilizar Unix Domain Sockets com AF_UNIX e SOCK_DGRAM,
em modo não bloqueante.

O socket será disponibilizado em:

    /run/cosmo/control.sock

O protocolo utilizará mensagens textuais com tamanho
máximo de 1024 bytes.

A entrada padrão será preservada como mecanismo
alternativo de interação.

## Justificativa

- Preservação dos limites das mensagens.
- Comunicação local sem servidor TCP.
- Integração com permissões do sistema de arquivos.
- Ausência de bloqueio durante a recepção.
- Baixo acoplamento entre os processos.
- Ausência de dependências externas.

## Consequências positivas

- Modularização da aplicação.
- Possibilidade de integração com módulos de percepção.
- Testabilidade independente do hardware.
- Separação entre produção e processamento de comandos.

## Limitações

- Ausência de confirmação de processamento no protocolo.
- Possibilidade de falha no envio por saturação da fila.
- Limitação do tamanho das mensagens.
- Dependência das interfaces POSIX/Linux.
- Necessidade de gerenciamento do ciclo de vida do socket.

## Validação

- Testes de integração utilizando sockets reais.
- Validação de argumentos e mensagens inválidas.
- Testes de gerenciamento de recursos.
- Verificação com ASan e UBSan.
- Cobertura de código do módulo IPC.
- Validação inicial na Raspberry Pi Zero W.

A validação após reinicialização completa do hardware
permanece pendente.
