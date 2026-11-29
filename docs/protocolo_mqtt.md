# Interfaces, Protocolos e Comunicação MQTT — Smart Pill Box

Este documento especifica a arquitetura de rede e a troca de mensagens utilizadas pelo protótipo **Smart Pill Box** para envio de telemetria de adesão medicamentosa e recebimento de comandos remotos.

---

## 1. Pilha de Comunicação e Rede

* **Camada de Rede / Enlace:** Conexão sem fio **Wi-Fi (`IEEE 802.11 b/g/n`)** utilizando o transceptor integrado do **ESP32** (`WiFi.h`). Na simulação no Wokwi, é utilizada a rede virtual `Wokwi-GUEST`.
* **Camada de Transporte:** **TCP/IP**, com conexão cliente-servidor na porta **TCP 1883** para o *Broker* MQTT (`broker.hivemq.com`, podendo ser substituído por outro *broker* compatível, como o Eclipse Mosquitto).
* **Camada de Aplicação:** Protocolo **MQTT** (*Message Queuing Telemetry Transport*), baseado no modelo *Publish/Subscribe* sobre TCP/IP por meio da biblioteca `PubSubClient`.

---

## 2. Tópicos e Formato das Mensagens

| Tópico | Direção | Finalidade | Exemplo de Payload |
| :--- | :--- | :--- | :--- |
| `pillbox/paciente/status` | **Publish** (ESP32 $\rightarrow$ Broker) | Registra o resultado da janela de dose (`"TOMADO"` ou `"ESQUECIDO"`) e o peso medido em gramas | `{"status":"TOMADO","peso_g":10.0}` |
| `pillbox/paciente/peso_atual` | **Publish** (ESP32 $\rightarrow$ Broker) | Informa a massa atualizada da bandeja após a conclusão do evento | `10.0` |
| `pillbox/paciente/config` | **Subscribe** (Broker $\rightarrow$ ESP32) | Recebe instruções de configuração/controle remoto para o dispositivo | `NOVA_DOSE` |

---

## 3. Fluxo de Comunicação na Operação

1. **Conexão e Assinatura:** Após conectar-se ao Wi-Fi, o ESP32 abre a conexão TCP com o *Broker* MQTT na porta `1883` e executa `mqttClient.subscribe("pillbox/paciente/config")`.
2. **Publicação de Adesão (`"TOMADO"`):** Quando o sensor HX711 identifica redução de massa igual ou superior a `LIMIAR_COMPRIMIDO_G` dentro da janela de tolerância, os atuadores (`GPIO 18` e `GPIO 19`) são desligados e o ESP32 publica o JSON de confirmação em `pillbox/paciente/status` e o valor numérico em `pillbox/paciente/peso_atual`.
3. **Publicação de Omissão (`"ESQUECIDO"`):** Caso o tempo da janela termine sem retirada detectada, os atuadores são desligados e o ESP32 publica o status `"ESQUECIDO"` em `pillbox/paciente/status`.
4. **Recebimento de Comando Remoto:** Ao receber a mensagem `NOVA_DOSE` em `pillbox/paciente/config` (via função `callbackMQTT`), o ESP32 reativa `dosePendente = true` para iniciar um novo ciclo de monitoramento.