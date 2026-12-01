# Cosmo Robot — Raspberry Pi Zero W

Versão Linux do Cosmo Robot, projeto da IEEE Robotics and Automation Society (RAS) da Universidade Estadual de Feira de Santana (UEFS).

O projeto realiza a migração gradual das funcionalidades originalmente desenvolvidas para o RP2040 para a Raspberry Pi Zero W (BCM2835, ARM1176JZF-S), utilizando C11 e interfaces do Linux/POSIX. A implementação atual concentra-se no controlador de expressões, nas animações e na comunicação entre processos locais.

## Estado do projeto

Atualizado em 01/12/2026.

- [x] Configuração da Raspberry Pi e acesso remoto por SSH.
- [x] Comunicação I²C e renderização em um OLED SSD1306 de 128 × 64 pixels.
- [x] Máquina de estados para expressões e animações.
- [x] Execução sem terminal e inicialização automática via systemd.
- [x] Comunicação IPC por Unix Domain Socket, validada inicialmente na Raspberry Pi.
- [x] Testes de integração do IPC, sanitizers e cobertura de código.
- [x] Análise estática local e compilação cruzada dos objetos ARMv6.
- [ ] Validar a configuração versionada do serviço e o IPC após reinicialização completa da placa.
- [ ] Validar a linkagem cruzada com bibliotecas compatíveis com ARMv6.
- [ ] Investigar e otimizar o subsistema gráfico.
- [ ] Integrar botão, sensores infravermelho e ultrassônico e microfone INMP441.
- [ ] Avaliar reconhecimento de voz local e integração futura de câmera CSI.

As funcionalidades da versão RP2040 ainda não estão integralmente disponíveis nesta versão Linux.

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

- Validar a configuração do serviço e o IPC após reinicialização completa da Raspberry Pi.
- Investigar um sysroot compatível e validar a linkagem cruzada.
- Medir os custos de rasterização e transmissão do framebuffer antes de otimizar o driver SSD1306.
- Integrar os sensores e investigar captura e reconhecimento de voz compatíveis com o hardware disponível.

A arquitetura híbrida com RP2040 permanece uma alternativa em avaliação, não uma dependência da versão Linux atual. O notebook é uma ferramenta de desenvolvimento, não um componente permanente do robô.

## Referências

- [Decisões arquiteturais](docs/adr/)
- [Configuração da Raspberry Pi](https://www.raspberrypi.com/documentation/computers/configuration.html)
- [GPIO e pinagem da Raspberry Pi](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio)
- [Interface I²C em user space — Linux Kernel](https://docs.kernel.org/i2c/dev-interface.html)
- [Códigos de falha I²C — Linux Kernel](https://docs.kernel.org/i2c/fault-codes.html)
- [Versão RP2040 do Cosmo](https://github.com/IEEE-RAS/Cosmo-Robot/tree/cosmo_rp2040)
