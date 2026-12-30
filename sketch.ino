#include <stdint.h>
#include <stdio.h>

// Mapeamento de pinos (Hardware)
#define PIN_BATERIA_ADC 34
#define PIN_TEMP_ADC    35
#define PIN_LED_STATUS  2

// Estados da Máquina de Estados do OBC
typedef enum {
    STATE_BOOT,
    STATE_READ_SENSORS,
    STATE_PACK_TELEMETRY,
    STATE_TRANSMIT,
    STATE_LOW_POWER
} ObcState;

// Estrutura do Pacote de Telemetria (Protocolo Próprio)
typedef struct {
    uint8_t header;        // Byte de sincronismo (0xAA)
    uint32_t uptime_ms;    // Tempo de missão desde o boot
    float tensao_bateria;  // Volts (EPS)
    float temp_interna;    // Graus Celsius (Simulado)
    uint8_t alerta_bateria;// 1 = crítica, 0 = normal
    uint8_t checksum;      // Verificação de integridade
} TelemetryPacket;

ObcState currentState = STATE_BOOT;
TelemetryPacket pkt;

// Função para calcular Checksum simples (XOR dos bytes úteis)
uint8_t calcular_checksum(const TelemetryPacket *p) {
    uint8_t *bytes = (uint8_t *)p;
    uint8_t chk = 0;
    // Percorre todos os bytes menos o último (que é o próprio checksum)
    for (size_t i = 0; i < sizeof(TelemetryPacket) - 1; i++) {
        chk ^= bytes[i];
    }
    return chk;
}

void setup() {
    Serial.begin(115200);
    pinMode(PIN_LED_STATUS, OUTPUT);
    digitalWrite(PIN_LED_STATUS, LOW);
}

void loop() {
    switch (currentState) {
        case STATE_BOOT:
            Serial.println("[OBC] Inicializando subsistemas...");
            pkt.header = 0xAA;
            currentState = STATE_READ_SENSORS;
            break;

        case STATE_READ_SENSORS: {
            int raw_bat = analogRead(PIN_BATERIA_ADC);
            int raw_temp = analogRead(PIN_TEMP_ADC);

            // Conversão de ADC (0-4095) para grandezas físicas simuladas
            pkt.tensao_bateria = (raw_bat / 4095.0f) * 4.2f; // Bateria Li-Ion 0 a 4.2V
            pkt.temp_interna = ((raw_temp / 4095.0f) * 80.0f) - 20.0f; // -20°C a +60°C
            pkt.uptime_ms = millis();
            pkt.alerta_bateria = (pkt.tensao_bateria < 3.3f) ? 1 : 0;

            currentState = STATE_PACK_TELEMETRY;
            break;
        }

        case STATE_PACK_TELEMETRY:
            pkt.checksum = calcular_checksum(&pkt);
            currentState = STATE_TRANSMIT;
            break;

        case STATE_TRANSMIT:
            digitalWrite(PIN_LED_STATUS, HIGH);
            // Saída formatada para o monitor serial (estação solo)
            Serial.printf(
                "PKT|HDR:0x%02X|T:%lu ms|BAT:%.2fV|TEMP:%.1fC|ALRT:%u|CHK:0x%02X\n",
                pkt.header,
                (unsigned long)pkt.uptime_ms,
                pkt.tensao_bateria,
                pkt.temp_interna,
                pkt.alerta_bateria,
                pkt.checksum
            );
            delay(100);
            digitalWrite(PIN_LED_STATUS, LOW);
            currentState = STATE_LOW_POWER;
            break;

        case STATE_LOW_POWER:
            // Simula economia de energia (2 segundos em espera)
            delay(2000);
            currentState = STATE_READ_SENSORS;
            break;
    }
}
