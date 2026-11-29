# Hardware, Pinagem e Especificação do Gabinete — Smart Pill Box

Este documento descreve os componentes eletrônicos, o mapeamento de pinos e as dimensões de referência do gabinete e da bandeja do protótipo **Smart Pill Box**, alinhado à **ODS 3 (Saúde e Bem-Estar)**.

---

## 1. Plataforma de Desenvolvimento e Eletrônica

* **Microcontrolador:** ESP32 DevKit V1 (processador dual-core de 32 bits e transceptor Wi-Fi `802.11 b/g/n` de 2,4 GHz integrado), programado em **C/C++** via **Arduino IDE** e testado no simulador **Wokwi**.
* **Sensor de Massa:** Célula de carga acoplada ao módulo conversor analógico-digital de 24 bits **HX711**, responsável por aferir a massa da bandeja de medicamentos e detectar reduções associadas à retirada de doses.
* **Atuadores Locais:**
  * **Buzzer ativo:** conectado ao **GPIO 18**, emite sinal sonoro intermitente durante a janela de alerta da medicação.
  * **LED indicador:** conectado ao **GPIO 19** em série com um **resistor de 220 Ω**, fornece sinalização visual intermitente do alerta.

---

## 2. Tabela de Pinagem e Conexões

| Componente / Sinal | Pino no Módulo / Periférico | Pino no ESP32 | Observação |
| :--- | :--- | :--- | :--- |
| Alimentação positiva | `VCC` / `3V3` | `3V3` | Alimentação do módulo/circuito de referência |
| Terra comum | `GND` | `GND` | Referência de terra compartilhada |
| HX711 — Dados | `DT` | `GPIO 5` | Leitura serial de dados do conversor HX711 |
| HX711 — Clock | `SCK` | `GPIO 4` | Sinal de clock do conversor HX711 |
| Buzzer ativo | Positivo (`+`) | `GPIO 18` | Acionamento via `tone()` / `noTone()` |
| LED indicador | Ânodo (`+`) via `220 Ω` | `GPIO 19` | Acionamento digital (`HIGH` / `LOW`) |

---

## 3. Gabinete, Bandeja e Medidas de Referência (Prototipagem / Impressão 3D)

O projeto foi desenvolvido e validado em ambiente simulado (**Wokwi**), com dimensões estruturais planejadas para um gabinete compacto de bancada (adequado para fabricação por impressão 3D em PLA ou PETG em montagem física):

* **Caixa inferior (alojamento eletrônico):** dimensões internas de referência de **110 mm × 75 mm × 35 mm**, com compartimento para o ESP32, módulo HX711 e organização de cabos, além de aberturas laterais para ventilação e passagem de alimentação.
* **Bandeja superior removível (porta-medicamentos):** dimensões de referência de **100 mm × 65 mm × 20 mm**, subdividida em compartimentos para doses/cartelas, apoiada na extremidade livre da célula de carga com **folga perimetral de 2 mm** em relação às bordas da caixa para evitar atrito mecânico e manter a precisão da leitura de massa.
* **Suporte dos atuadores:** ponto de fixação frontal/superior para o **LED de 5 mm** e o **buzzer ativo**, garantindo visibilidade e audibilidade do alerta ao paciente.