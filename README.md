# Cosmo Robot (Raspberry Pi Zero W)

**Fork de trabalho experimental (`StheffannyNAlves/Cosmo-Robot`)** da versão Linux do Cosmo Robot, projeto da IEEE Robotics and Automation Society (RAS) da Universidade Estadual de Feira de Santana (UEFS). As alterações desenvolvidas neste fork só são promovidas ao repositório institucional (`IEEE-RAS/Cosmo-Robot`) após validação física no hardware.

O Cosmo é um robô móvel de mesa interativo e progressivamente autônomo vinculado ao IEEE RAS/UEFS, inspirado funcionalmente no **Anki Cozmo** e com referência física e estrutural no **Cozmars v2 / SMARS** (Thingiverse `4910801`; cubo companheiro `4657653`). Trata-se de três projetos distintos: o Anki Cozmo é a inspiração de produto e experiência, o Cozmars é uma referência aberta de construção física e o Cosmo é uma implementação própria voltada a integrar expressão, percepção, interação, mobilidade e processamento embarcado. A base validada neste repositório concentra-se atualmente no controlador de expressões faciais, nas animações e na comunicação entre processos locais, sem presumir chassi montado nem capacidades de visão, áudio autônomo, locomoção ou proteção antiqueda ainda não validadas em hardware.

A formação inicial do projeto no IEEE RAS/UEFS ocorreu em trio; a execução técnica do semestre 2026.2 (prototipagem, firmware, migração para Linux em C11, IPC, serviço `systemd`, CI e documentação) foi conduzida individualmente por Stheffanny N. Alves.

A plataforma alvo desta versão é a **Raspberry Pi Zero W** original (não a Zero 2 W: SoC `BCM2835`, `ARM1176JZF-S`, 1 núcleo a 1 GHz e 512 MB de RAM), utilizando C11 e interfaces Linux/POSIX na migração gradual das funcionalidades originalmente prototipadas em Arduino e RP2040. As placas RP2040 empregadas na prototipagem anterior eram hardware pessoal, e não dependência obrigatória ou coprocessador permanente garantido da versão Linux atual.

## Estado do projeto

Atualizado em 24/12/2026.

### Concluído / Validado em software ou bancada anterior

- [x] Driver próprio em C11 para OLED SSD1306 (128 × 64) via `/dev/i2c-1`.
- [x] Máquina de estados para 12 expressões faciais e ações de olhar/piscar.
- [x] Comunicação IPC (`AF_UNIX` / `SOCK_DGRAM` em `/run/cosmo/control.sock`), validada em bancada anterior e coberta por testes de integração em x86-64.
- [x] Unit `systemd` (`cosmo.service`) versionada; inicialização automática validada na instalação anterior da placa (revalidação pendente no cartão novo).
- [x] CI no GitHub Actions com GCC/Clang, ASan/UBSan, cobertura do IPC (≥ 95% linhas / ≥ 85% branches) e Cppcheck (0 diagnósticos).
- [x] Compilação cruzada de objetos ARMv6KZ/VFPv2 (`COMPILE_ONLY=ON`).

### Pendente: requer bancada / laboratório (previsto para março de 2027)

- [ ] Retomar o ambiente no novo cartão microSD (recebido em 24/12/2026 em substituição à mídia anterior, que pertencia ao líder do capítulo): gravar o Raspberry Pi OS, refazer a configuração inicial e reconstruir o hotspot Wi-Fi de manutenção (independente da conexão USB Gadget Ethernet/SSH).
- [ ] Revalidar a unit versionada `cosmo.service` e o IPC após reinicialização completa da Raspberry Pi Zero W no cartão novo.
- [ ] Realizar auditoria física do inventário (headers da Pi Zero W, cabo CSI da OV5647, sensores e alimentação) antes de novas compras (escopo congelado em 12/11/2026).
- [ ] Integrar botão, sensores ultrassônico (HC-SR04), infravermelho (IR) e microfone I²S (INMP441) à versão Linux.
- [ ] Validar captura da câmera CSI OV5647 (`libcamera` C++ vs. GStreamer) e definir sensores inferiores dedicados para proteção antiqueda determinística antes de qualquer locomoção autônoma em mesa.

### Pendente: pode avançar offline (simulação, arquitetura e CI)

- [ ] Investigar sysroot compatível com ARMv6/VFPv2 para linkagem cruzada completa do binário.
- [ ] Medir custos de rasterização e transmissão do framebuffer antes de otimizar `ssd1306.c`.
- [ ] Estruturar experimento opcional de TinyML / *sim-to-real* em modo observador (simulador + baseline clássico vs. inferência compacta em C comunicando via IPC, sem substituir camadas determinísticas de segurança).

As funcionalidades da versão RP2040 ainda não estão integralmente disponíveis nesta versão Linux, e a demonstração anterior de reconhecimento de voz por palavras-chave foi executada com Vosk em notebook hospedeiro, não de forma autônoma na Raspberry Pi Zero W.

## Arquitetura

```mermaid
flowchart TD
    Terminal[Terminal / stdin] --> Core[Cosmo Core — main.c]
    Clientes[Processos locais] --> IPC[IPC — AF_UNIX / SOCK_DGRAM]
    IPC --> Core
    Core --> Eyes[Expressões e animações — eyes.c]
    Eyes --> Driver[Driver SSD1306 — ssd1306.c]
    Driver --> Display[OLED — I2C]
```

O núcleo utiliza um único fluxo de execução, com uma máquina de estados para piscar e movimentar os olhos. A temporização é baseada no relógio monotônico do Linux. O recebimento de comandos por socket é não bloqueante, mas a atualização do display por I²C é síncrona.

A aquisição e o processamento de áudio, sensores e imagens poderão ser implementados em módulos independentes, enviando eventos ao núcleo. O socket atual é um canal de controle, não um canal de transmissão contínua de áudio ou vídeo.

## Hardware

| Componente | Configuração atual |
| --- | --- |
| Raspberry Pi | Zero W original — ARMv6KZ, 32 bits, VFPv2 |
| Display | SSD1306, 128 × 64 pixels, monocromático |
| Interface | I²C de hardware, `/dev/i2c-1` |
| Endereço | `0x3C` |
| Frequência testada | 100 kHz |
| Framebuffer | 1.024 bytes |

### Ligação do OLED

| Sinal | Pino físico | Função |
| --- | ---: | --- |
| VCC | 2 | 5 V, no módulo utilizado em bancada |
| GND | 6 | Terra |
| SDA | 3 | GPIO2 / SDA1 |
| SCL (SCK) | 5 | GPIO3 / SCL1 |

**Atenção:** a alimentação em 5 V corresponde ao módulo testado, não a uma especificação universal dos módulos SSD1306. Os GPIOs da Raspberry Pi operam em 3,3 V e não são tolerantes a 5 V. Verifique a alimentação permitida e os pull-ups do módulo antes de conectá-lo; se necessário, utilize adequação de nível lógico bidirecional para I²C. Desligue a placa antes de alterar as conexões e confira a orientação dos pinos físicos.

O driver atual controla um único display. Os dois olhos são desenhados no mesmo framebuffer; dois displays independentes ainda não são suportados.

### Configuração do I²C

No Raspberry Pi OS, habilite o controlador em `/boot/firmware/config.txt`:

```ini
dtparam=i2c_arm=on
dtparam=i2c_arm_baudrate=100000
```

Não utilize simultaneamente um overlay `i2c-gpio` nos GPIOs 2 e 3. Reinicie a placa após modificar a configuração.

```bash
ls -l /dev/i2c-*
pinctrl get 2-3
```

Se `i2c-tools` estiver instalado, o endereço pode ser investigado com o serviço Cosmo parado:

```bash
i2cdetect -l
sudo i2cdetect -y 1 0x3c 0x3d
```

## Compilação e execução

Requisitos para a execução completa: Raspberry Pi OS, compilador C com suporte a C11, cabeçalhos Linux/POSIX e acesso ao barramento I²C. CMake 3.16 ou superior é opcional para a compilação nativa.

Durante o desenvolvimento da feature IPC, utilize a branch `feat/linux-ipc` do fork. Após sua integração, a branch de referência será `linux`.

```bash
git clone -b feat/linux-ipc https://github.com/StheffannyNAlves/Cosmo-Robot.git
cd Cosmo-Robot
```

### GCC na Raspberry Pi

```bash
gcc -std=c11 -D_POSIX_C_SOURCE=200809L \
    -Wall -Wextra -Wpedantic -Iinclude \
    src/main.c src/ssd1306.c src/eyes.c src/ipc.c \
    -o cosmo_linux
```

### CMake

```bash
cmake -S . -B build-linux -DBUILD_TESTING=OFF
cmake --build build-linux --parallel
```

O executável será gerado em `build-linux/cosmo_linux`.

### Execução interativa

Na Raspberry Pi, com permissão de acesso ao I²C, execute o binário correspondente ao método de compilação escolhido. Se o serviço Cosmo estiver ativo, pare-o antes para evitar que dois processos controlem o display simultaneamente.

```bash
./cosmo_linux
# ou: ./build-linux/cosmo_linux
```

Digite um comando por linha. As animações continuam enquanto o programa aguarda comandos. Use `Ctrl+C` para solicitar o encerramento.

| Tipo | Comandos |
| --- | --- |
| Expressões | `E:NORMAL`, `E:FELIZ`, `E:BRAVO`, `E:TRISTE`, `E:SURPRESO`, `E:CONFUSO` |
| Expressões adicionais | `E:SONOLENTO`, `E:ANIMADO`, `E:APAIXONADO`, `E:CURIOSO`, `E:ASSUSTADO`, `E:ATENTO` |
| Ações | `A:PISCAR`, `A:ESQUERDA`, `A:DIREITA`, `A:CENTRO` |

As reações são temporárias, com retorno à expressão normal. A entrada padrão é desativada quando chega ao fim, sem interromper o laço de animação.

## Comunicação entre processos (IPC)

| Propriedade | Implementação |
| --- | --- |
| Família | `AF_UNIX` |
| Tipo | `SOCK_DGRAM` |
| Recepção | Não bloqueante |
| Formato | Um comando textual por datagrama, sem terminador NUL ou quebra de linha |
| Tamanho máximo | 1.024 bytes por mensagem |
| Ativação | Variável de ambiente `COSMO_IPC_PATH` |
| Socket do serviço | `/run/cosmo/control.sock` |

Mensagens vazias, acima do limite, incompatíveis com a capacidade do buffer ou contendo NUL são rejeitadas. A entrega de um datagrama não representa confirmação de processamento do comando. Não existe mecanismo de ACK no protocolo atual.

Para enviar um comando ao serviço ativo, execute na Raspberry Pi como o usuário autorizado (`cosmo`, na configuração versionada):

```bash
sudo -u cosmo python3 - <<'PY'
import socket

with socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM) as client:
    client.sendto(b"E:FELIZ", "/run/cosmo/control.sock")
PY
```

O Python é utilizado apenas como cliente de diagnóstico neste exemplo. O núcleo não depende dele.

## Serviço systemd

A configuração de referência está em [`deploy/systemd/cosmo.service`](deploy/systemd/cosmo.service). Ela utiliza o usuário `cosmo`, o grupo suplementar `i2c`, o diretório `/run/cosmo` e reinicialização em caso de falha.

O executável esperado pela unit está em `/home/cosmo/Cosmo-Robot/cosmo_linux`.

Na placa já configurada, consulte o estado e os logs:

```bash
systemctl cat cosmo.service
systemctl status cosmo.service
journalctl -u cosmo.service -n 50 --no-pager
ls -l /run/cosmo/control.sock
```

Para interromper o serviço durante testes manuais e retomá-lo depois:

```bash
sudo systemctl stop cosmo.service
# Realize o teste manual e encerre o executável antes de retomar o serviço.
sudo systemctl start cosmo.service
```

A inicialização automática foi validada na configuração anterior da placa; o IPC também foi testado em execução e após reiniciar o serviço. A comparação da unit versionada com a configuração efetiva e o teste do IPC após um reboot completo da placa ainda estão pendentes. Não substitua a unit instalada sem conferir seus caminhos, permissões e drop-ins.

## Testes e qualidade de software

Os testes de integração do IPC utilizam sockets reais e podem ser executados em Linux x86-64 sem OLED ou Raspberry Pi.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
```

O workflow [`Linux CI`](.github/workflows/ci-linux.yml) configura as seguintes verificações:

| Job | Finalidade |
| --- | --- |
| GCC e Clang | Compilação rigorosa e testes de integração |
| ASan + UBSan | Detecção de problemas de memória e comportamento indefinido nos caminhos executados |
| Code Coverage | Cobertura de linhas e ramificações do IPC, relatórios HTML e XML |
| Static Analysis | Análise estática com Cppcheck |
| ARMv6 Objects | Compilação cruzada e verificação dos atributos ELF |

### Resultados de referência

| Métrica | Resultado local | Critério de aceitação |
| --- | ---: | ---: |
| Testes de integração | 22/22 | Todos aprovados |
| Cobertura de linhas do IPC | 97,7% | ≥ 95% |
| Cobertura de funções do IPC | 100% | — |
| Cobertura de ramificações do IPC | 91,7% | ≥ 85% |
| Diagnósticos Cppcheck | 0 | Nenhum diagnóstico não suprimido |

A cobertura refere-se a `src/ipc.c`, não à aplicação completa. Os resultados não substituem testes físicos nem garantem ausência de defeitos.

### Cobertura local

Com GCC e gcovr instalados:

```bash
CC=gcc cmake -S . -B build-coverage \
    -DCMAKE_BUILD_TYPE=Debug \
    -DBUILD_TESTING=ON -DENABLE_COVERAGE=ON
cmake --build build-coverage --target test_ipc
ctest --test-dir build-coverage --output-on-failure --no-tests=error
mkdir -p build-coverage/report
gcovr -r . build-coverage \
    --filter 'src/ipc\.c$' \
    --gcov-executable "$(gcc -print-prog-name=gcov)" \
    --html-details build-coverage/report/index.html \
    --print-summary --fail-under-line 95 --fail-under-branch 85
```

Os relatórios da CI são publicados no artefato `ipc-quality-reports` na página de [execuções do GitHub Actions](https://github.com/StheffannyNAlves/Cosmo-Robot/actions).

## Compilação cruzada ARMv6

A toolchain CMake seleciona o processador ARM1176JZF-S, modo ARM, VFPv2 e ABI hard-float. Com o compilador cruzado `arm-linux-gnueabihf-gcc`, binutils correspondente e cabeçalhos ARM instalados:

```bash
cmake -S . -B build-armv6-objects \
    -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/armv6-linux.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DCOMPILE_ONLY=ON -DBUILD_TESTING=OFF
cmake --build build-armv6-objects --parallel

arm-linux-gnueabihf-readelf -A \
    build-armv6-objects/CMakeFiles/cosmo_linux.dir/src/*.o
```

Os quatro objetos foram validados localmente com os atributos ARMv6KZ, VFPv2 e hard-float.

**Limitação:** `COMPILE_ONLY=ON` não produz um executável. As bibliotecas armhf da toolchain Ubuntu inspecionadas apresentam requisitos ARMv7/VFPv3. A linkagem cruzada e a execução de um binário produzido dessa maneira dependem de uma toolchain ou sysroot compatível com a Pi Zero W. Até essa validação, a compilação nativa na Raspberry Pi é a referência para execução no hardware.

Os resultados da comparação entre `-O0`, `-O2`, `-O3` e `-Os` estão no [ADR-0003](docs/adr/0003-compilacao-armv6.md). O tamanho dos objetos não representa a RAM total do processo nem o desempenho em execução.

## Organização do código

```text
.
├── .github/workflows/ci-linux.yml
├── cmake/toolchains/armv6-linux.cmake
├── deploy/systemd/cosmo.service
├── docs/adr/
├── include/
│   ├── eyes.h
│   ├── ipc.h
│   └── ssd1306.h
├── src/
│   ├── main.c
│   ├── eyes.c
│   ├── ipc.c
│   └── ssd1306.c
├── tests/integration/test_ipc.c
└── CMakeLists.txt
```

| Módulo | Responsabilidade |
| --- | --- |
| `main.c` | Laço principal, máquina de estados, temporização e interpretação de comandos. |
| `eyes.c` | Expressões faciais e lógica gráfica. |
| `ssd1306.c` | Inicialização do display, framebuffer, primitivas gráficas e transmissão I²C. |
| `ipc.c` | Inicialização, recepção, validação de datagramas e encerramento do socket. |
| `tests/integration/` | Testes automatizados do IPC. |
| `docs/adr/` | Registros de decisões arquiteturais. |

## Registro de bancada

Na primeira integração do OLED, em 27/11/2026, foram investigadas falhas `EIO` e `ENXIO` envolvendo orientação dos pinos, soldagem dos headers, alimentação e comunicação I²C. Após a correção da orientação e da soldagem (com auxílio de Daniel), o módulo respondeu em `0x3C` no barramento de hardware e a aplicação passou a renderizar os olhos.

A alimentação do módulo testado funcionou em 5 V, observadas as ressalvas de níveis lógicos descritas na seção de hardware. O overlay I²C por software foi utilizado apenas durante o diagnóstico.

## Próximos passos

As pendências detalhadas estão organizadas em [Estado do projeto](#estado-do-projeto) conforme a dependência de acesso físico ao hardware:

- **Frente offline (imediata):** avançar na investigação de sysroot ARMv6/VFPv2 para linkagem cruzada, na medição do subsistema gráfico (`ssd1306.c`) e na estruturação do experimento opcional de TinyML / *sim-to-real* em modo observador.
- **Frente de bancada (prevista para março de 2027):** retomar o ambiente no novo cartão microSD, revalidar `cosmo.service` e IPC após reinicialização completa, realizar a auditoria física do inventário antes de novas compras e integrar botão, sensores, microfone I²S, câmera CSI e proteção antiqueda determinística antes de qualquer locomoção autônoma em mesa ou promoção ao repositório institucional.

A arquitetura híbrida com RP2040 permanece uma alternativa opcional em avaliação, não uma dependência da versão Linux atual (uma divisão Pi e microcontrolador exigiria hardware dedicado e justificativa formal). O notebook é apenas ferramenta de desenvolvimento, não um componente operacional do robô.

## Referências

- [Decisões arquiteturais](docs/adr/)
- [Configuração da Raspberry Pi](https://www.raspberrypi.com/documentation/computers/configuration.html)
- [GPIO e pinagem da Raspberry Pi](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio)
- [Interface I²C em user space — Linux Kernel](https://docs.kernel.org/i2c/dev-interface.html)
- [Códigos de falha I²C — Linux Kernel](https://docs.kernel.org/i2c/fault-codes.html)
- [Versão RP2040 do Cosmo](https://github.com/IEEE-RAS/Cosmo-Robot/tree/cosmo_rp2040)
