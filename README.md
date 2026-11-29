# Smart Pill Box — Organizador de Medicamentos Inteligente (IoT / ODS 3)

[![Platform](https://img.shields.io/badge/Platform-ESP32-0284c7?style=flat-square)](https://www.espressif.com/)
[![Protocol](https://img.shields.io/badge/Protocol-MQTT%20over%20TCP%2FIP-16a34a?style=flat-square)](https://mqtt.org/)
[![IDE & Sim](https://img.shields.io/badge/IDE%20%26%20Sim-Arduino%20IDE%20%7C%20Wokwi-d97706?style=flat-square)](https://wokwi.com/)
[![SDG](https://img.shields.io/badge/UN%20SDG-3.%20Sa%C3%BAde%20e%20Bem--Estar-e11d48?style=flat-square)](https://sdgs.un.org/goals/goal3)

Protótipo de sistema embarcado IoT voltado ao **Objetivo de Desenvolvimento Sustentável 3 (Saúde e Bem-Estar)**, projetado para auxiliar na adesão medicamentosa de pacientes por meio do monitoramento de massa da bandeja de comprimidos, alertas locais audiovisuais e telemetria remota via **MQTT** sobre **TCP/IP**.

---

## Sumário

- [1. Visão Geral e Como Reproduzir](#1-visão-geral-e-como-reproduzir)
- [2. Software Embarcado e Documentação do Código](#2-software-embarcado-e-documentação-do-código)
- [3. Hardware, Gabinete e Medidas do Protótipo](#3-hardware-gabinete-e-medidas-do-protótipo)
- [4. Interfaces, Protocolos e Comunicação em Rede (TCP/IP + MQTT)](#4-interfaces-protocolos-e-comunicação-em-rede-tcpip--mqtt)
- [5. Estrutura do Repositório](#5-estrutura-do-repositório)

---

## 1. Visão Geral e Como Reproduzir

### Como Funciona
1. **Inicialização:** O **ESP32** ativa o Wi-Fi (`802.11 b/g/n`), realiza a tara da célula de carga via conversor **HX711** e estabelece conexão com o *Broker* MQTT.
2. **Alerta de Dose:** Ao atingir o horário prescrito (ou disparar o ciclo de teste), o sistema aciona de forma intermitente o **Buzzer ativo (`GPIO 18`)** e o **LED indicador (`GPIO 19`)** dentro de uma janela de tolerância.
3. **Detecção de Adesão:** Durante a janela, o ESP32 monitora continuamente a variação de massa no HX711. Uma queda de massa igual ou superior ao limiar configurado indica retirada do medicamento: os atuadores são desligados e o status `"TOMADO"` é publicado via MQTT.
4. **Omissão de Dose:** Caso a janela expire sem redução de massa compatível com retirada, os atuadores são silenciados e o status `"ESQUECIDO"` é publicado para notificação/registro remoto.

### Passo a Passo para Reproduzir (Simulação no Wokwi ou Arduino IDE)
1. Acesse o **Wokwi** (ou abra a **Arduino IDE** com o suporte a placas ESP32 instalado).
2. Monte o circuito com **ESP32 DevKit V1**, **módulo HX711 + célula de carga**, **buzzer ativo**, **LED** e **resistor de 220 Ω** conforme a tabela de pinagem da Seção 3.
3. Instale/inclua as bibliotecas `HX711 Arduino Library` e `PubSubClient` (presentes em `firmware/smart_pill_box/libraries.txt`).
4. Cole o conteúdo de `firmware/smart_pill_box/smart_pill_box.ino` no editor e inicie a simulação ou faça o *upload* para a placa.
5. Abra o **Serial Monitor** a **115200 bps** para acompanhar as leituras de massa, o acionamento dos atuadores e os logs de publicação/assinatura MQTT.

---

## 2. Software Embarcado e Documentação do Código

O código principal encontra-se em [`firmware/smart_pill_box/smart_pill_box.ino`](firmware/smart_pill_box/smart_pill_box.ino), desenvolvido em **C/C++** para ESP32:

* **Gerenciamento de Rede e MQTT (`conectarWiFi()`, `conectarMQTT()`, `callbackMQTT()`):** utiliza `WiFi.h` para conectar à rede Wi-Fi (`Wokwi-GUEST` na simulação) e `PubSubClient.h` para manter a sessão MQTT, assinar `pillbox/paciente/config` e tratar comandos remotos (como `NOVA_DOSE`).
* **Aquisição e Limiar de Massa (`balanca.begin()`, `balanca.tare()`, `balanca.get_units()`):** realiza a leitura digital do HX711, compara `pesoReferencia` com `pesoAtual` e valida se houve redução maior ou igual a `LIMIAR_COMPRIMIDO_G`.
* **Controle de Atuadores e Janela Temporal (`millis()`):** controla o acionamento intermitente do LED (`digitalWrite`) e do buzzer (`tone` / `noTone`) de forma não bloqueante em relação ao tempo decorrido da janela de tolerância.
* **Publicação de Telemetria (`publicarEventoMQTT()`):** monta e publica o *payload* JSON de status e o valor de massa atualizado nos tópicos configurados.

---

## 3. Hardware, Gabinete e Medidas do Protótipo

### Componentes e Pinagem
| Componente / Módulo | Função no Projeto | Interface / Pino no ESP32 |
| :--- | :--- | :--- |
| **ESP32 DevKit V1** | Microcontrolador principal e transceptor Wi-Fi (`802.11 b/g/n`) | Alimentação `3V3` e `GND` |
| **Módulo HX711 + Célula de Carga** | Conversor 24-bit e sensor de massa para detectar retirada de doses | `DT` $\rightarrow$ `GPIO 5` / `SCK` $\rightarrow$ `GPIO 4` |
| **Buzzer Ativo** | Alerta sonoro local no horário da medicação | `GPIO 18` |
| **LED Indicador + Resistor (220 Ω)** | Alerta visual local do estado da dose | `GPIO 19` (com resistor em série) |

### Gabinete, Bandeja e Impressão 3D (Especificação de Prototipagem)
Na etapa atual, o circuito foi validado em ambiente de simulação eletrônica (**Wokwi**), com estrutura dimensionada para montagem física em gabinete compacto de bancada (ex.: impressão 3D em PLA/PETG, caso fabricado fisicamente):

* **Compartimento eletrônico inferior (ESP32 + HX711 + fiação):** dimensões internas de referência de **110 mm × 75 mm × 35 mm**, com frestas de ventilação e passagens de cabos.
* **Bandeja superior removível sobre célula de carga:** dimensões de referência de **100 mm × 65 mm × 20 mm**, dividida em células para cartelas/comprimidos, apoiada na extremidade móvel da célula de carga (tipo barra de flexão) com folga lateral de **2 mm** para evitar atrito mecânico que distorça a leitura de massa.
* **Suporte frontal dos atuadores:** alojamento para o LED de **5 mm** e o buzzer ativo na face frontal/superior visível ao paciente.

---

## 4. Interfaces, Protocolos e Comunicação em Rede (TCP/IP + MQTT)

* **Camada de Rede e Transporte:** comunicação sem fio **Wi-Fi (`IEEE 802.11 b/g/n`)** sobre pilha **TCP/IP**, utilizando a porta padrão **TCP 1883** para comunicação com o *Broker* MQTT (`broker.hivemq.com`, configurável para outro *broker* compatível como Eclipse Mosquitto).
* **Protocolo de Aplicação:** **MQTT** (*Message Queuing Telemetry Transport*), modelo *Publish/Subscribe* leve e assíncrono, adequado a dispositivos IoT com recursos limitados.

### Tópicos e Payloads MQTT
| Tópico | Direção | Descrição e Exemplo de Payload |
| :--- | :--- | :--- |
| `pillbox/paciente/status` | **Publish** (ESP32 $\rightarrow$ Broker) | Informa o desfecho da janela de dose (`"TOMADO"` ou `"ESQUECIDO"`) e o peso aferido: `{"status":"TOMADO","peso_g":10.0}` |
| `pillbox/paciente/peso_atual` | **Publish** (ESP32 $\rightarrow$ Broker) | Publica a massa atualizada na bandeja em gramas: `10.0` |
| `pillbox/paciente/config` | **Subscribe** (Broker $\rightarrow$ ESP32) | Recebe comandos/ajustes remotos, como o agendamento de nova dose: `NOVA_DOSE` |

---

## 5. Estrutura do Repositório

```text
├── README.md
├── firmware/
│   └── smart_pill_box/
│       ├── smart_pill_box.ino
│       └── libraries.txt
├── docs/
│   ├── hardware_e_gabinete.md
│   └── protocolo_mqtt.md
└── diagrams/
