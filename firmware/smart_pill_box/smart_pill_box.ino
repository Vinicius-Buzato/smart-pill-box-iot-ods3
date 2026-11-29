/*
 * Projeto: Smart Pill Box (Organizador de Medicamentos Inteligente - ODS 3)
 * Plataforma: ESP32 DevKit V1 (Wi-Fi 802.11 b/g/n integrado)
 * Sensor: Célula de carga + Módulo Conversor HX711 (DT = GPIO 5, SCK = GPIO 4)
 * Atuadores: Buzzer ativo (GPIO 18) e LED indicador com resistor de 220 ohms (GPIO 19)
 * Comunicação: TCP/IP sobre Wi-Fi com protocolo MQTT (PubSubClient)
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include "HX711.h"

// --- Definição de pinos (Hardware / Wokwi) ---
const int PINO_HX711_DT  = 5;
const int PINO_HX711_SCK = 4;
const int PINO_BUZZER    = 18;
const int PINO_LED       = 19;

// --- Configuração da rede Wi-Fi ---
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";

// --- Configuração do Broker MQTT ---
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* TOPICO_STATUS = "pillbox/paciente/status";
const char* TOPICO_PESO   = "pillbox/paciente/peso_atual";
const char* TOPICO_CONFIG = "pillbox/paciente/config";

// --- Parâmetros de calibração e lógica de adesão ---
const float FATOR_CALIBRACAO = 0.42;              // Ajuste conforme calibração da célula de carga
const float LIMIAR_COMPRIMIDO_G = 1.0;            // Queda mínima de massa (g) para indicar retirada
const unsigned long JANELA_TOLERANCIA_MS = 20000; // Janela de teste no simulador (20 s)

HX711 balanca;
WiFiClient espClient;
PubSubClient mqttClient(espClient);

float pesoReferencia = 0.0;
bool dosePendente = true;

// Trata mensagens recebidas nos tópicos assinados (Subscribe)
void callbackMQTT(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  Serial.print("[MQTT SUBSCRIBE] Topico: ");
  Serial.print(topic);
  Serial.print(" | Mensagem: ");
  Serial.println(msg);

  if (msg == "NOVA_DOSE") {
    dosePendente = true;
    Serial.println("[SISTEMA] Nova janela de medicacao ativada remotamente via MQTT.");
  }
}

// Estabelece conexão com a rede Wi-Fi (camada de rede/enlace)
void conectarWiFi() {
  Serial.print("[WIFI] Conectando a ");
  Serial.print(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println("\n[WIFI] Conectado! Endereco IP: " + WiFi.localIP().toString());
}

// Estabelece conexão com o Broker MQTT via TCP/IP e assina o tópico de configuração
void conectarMQTT() {
  while (!mqttClient.connected()) {
    String clientId = "SmartPillBox-ESP32-" + String(random(0xffff), HEX);
    Serial.print("[MQTT] Conectando ao broker " + String(MQTT_BROKER) + "... ");

    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("Conectado!");
      mqttClient.subscribe(TOPICO_CONFIG);
      Serial.println("[MQTT] Assinado topico: " + String(TOPICO_CONFIG));
    } else {
      Serial.print("Falha (rc=");
      Serial.print(mqttClient.state());
      Serial.println("). Nova tentativa em 2s...");
      delay(2000);
    }
  }
}

// Publica status da dose e massa atual em gramas nos tópicos MQTT
void publicarEventoMQTT(const char* statusDose, float pesoAtual) {
  if (!mqttClient.connected()) {
    conectarMQTT();
  }
  mqttClient.loop();

  char payloadStatus[100];
  snprintf(payloadStatus, sizeof(payloadStatus),
           "{\"status\":\"%s\",\"peso_g\":%.1f}", statusDose, pesoAtual);

  char payloadPeso[20];
  snprintf(payloadPeso, sizeof(payloadPeso), "%.1f", pesoAtual);

  bool okStatus = mqttClient.publish(TOPICO_STATUS, payloadStatus);
  bool okPeso   = mqttClient.publish(TOPICO_PESO, payloadPeso);

  Serial.println("--------------------------------------------------");
  Serial.println("[MQTT PUBLISH] Topico: " + String(TOPICO_STATUS));
  Serial.println("[MQTT PUBLISH] Payload: " + String(payloadStatus));
  Serial.println("[MQTT PUBLISH] Topico: " + String(TOPICO_PESO) + " -> " + String(payloadPeso) + " g");
  Serial.println("[MQTT BROKER]  Status envio: " + String(okStatus && okPeso ? "OK" : "ERRO"));
  Serial.println("--------------------------------------------------");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== INICIALIZANDO SMART PILL BOX (ODS 3) ===");

  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_LED, OUTPUT);
  digitalWrite(PINO_BUZZER, LOW);
  digitalWrite(PINO_LED, LOW);

  // Inicializa e tara o conversor HX711
  balanca.begin(PINO_HX711_DT, PINO_HX711_SCK);
  balanca.set_scale(FATOR_CALIBRACAO);
  balanca.tare();
  Serial.println("[SENSOR] HX711 inicializado e tarado.");

  // Conecta à rede Wi-Fi e ao Broker MQTT
  conectarWiFi();
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(callbackMQTT);
  conectarMQTT();

  // Aguarda ajuste inicial da massa na bandeja durante a simulação/teste
  Serial.println("\n[INSTRUCAO] Ajuste o peso inicial na celula de carga (ex.: 20 g) nos proximos 5s...");
  delay(5000);
  pesoReferencia = balanca.get_units(5);
  Serial.print("[SENSOR] Peso de referencia registrado: ");
  Serial.print(pesoReferencia, 1);
  Serial.println(" g");
}

void loop() {
  if (!mqttClient.connected()) {
    conectarMQTT();
  }
  mqttClient.loop();

  if (dosePendente) {
    Serial.println("\n>>> [ALARME] JANELA DE MEDICACAO ATIVA! <<<");
    Serial.println("[ATUADORES] Acionando Buzzer (GPIO 18) e LED (GPIO 19)...");

    unsigned long inicioJanela = millis();
    bool doseConfirmada = false;

    while ((millis() - inicioJanela) < JANELA_TOLERANCIA_MS && !doseConfirmada) {
      mqttClient.loop();

      // Alerta audiovisual intermitente
      digitalWrite(PINO_LED, HIGH);
      tone(PINO_BUZZER, 1000);
      delay(250);

      digitalWrite(PINO_LED, LOW);
      noTone(PINO_BUZZER);
      delay(250);

      // Leitura contínua da massa no HX711
      float pesoAtual = balanca.get_units(3);
      float diferenca = pesoReferencia - pesoAtual;

      Serial.print("[MONITORAMENTO] Peso atual: ");
      Serial.print(pesoAtual, 1);
      Serial.print(" g | Queda: -");
      Serial.print(diferenca > 0 ? diferenca : 0.0, 1);
      Serial.println(" g");

      // Verifica se houve retirada de comprimido dentro da janela
      if (diferenca >= LIMIAR_COMPRIMIDO_G) {
        doseConfirmada = true;
        digitalWrite(PINO_LED, LOW);
        noTone(PINO_BUZZER);

        Serial.println("\n[EVENTO] Retirada de medicamento detectada! Desligando atuadores.");
        publicarEventoMQTT("TOMADO", pesoAtual);
        pesoReferencia = pesoAtual;
      }
    }

    // Se o tempo esgotar sem retirada de massa
    if (!doseConfirmada) {
      digitalWrite(PINO_LED, LOW);
      noTone(PINO_BUZZER);
      float pesoFinal = balanca.get_units(3);

      Serial.println("\n[ALERTA] Janela de tolerancia expirada sem retirada! Silenciando atuadores.");
      publicarEventoMQTT("ESQUECIDO", pesoFinal);
    }

    dosePendente = false;
    Serial.println("[SISTEMA] Ciclo finalizado. Aguardando proximo comando/agendamento...");
  }

  delay(500);
}