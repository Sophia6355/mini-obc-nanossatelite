# Mini-OBC — Computador de Bordo e Telemetria para Nanossatélite

Projeto que desenvolvi para praticar **sistemas embarcados**, **firmware em C** e conceitos básicos da área espacial, tomando como referência a arquitetura de CubeSats.

A ideia foi simular um **On-Board Computer (OBC)** simples que lê dados de bateria e temperatura, monta um pacote de telemetria próprio com verificação de erro (*checksum* XOR) e organiza o funcionamento por meio de uma máquina de estados.

**Simulação no Wokwi:** [Testar o projeto no navegador](https://wokwi.com/projects/484865678949033985)

---

## Como o sistema funciona

```mermaid
flowchart LR
    subgraph SENSORES["Sensores Simulados"]
        BAT["Potenciômetro 1\nTensão da Bateria (0–4.2V)"]
        TEMP["Potenciômetro 2\nTemperatura (-20°C a +60°C)"]
    end

    subgraph OBC["ESP32 — Mini-OBC"]
        ADC["Leitura ADC\n(Pinos 34 e 35)"]
        FSM["Máquina de Estados\nBOOT → LEITURA → PACOTE\n→ TX → LOW_POWER"]
        CHK["Checksum\n(XOR byte a byte)"]
    end

    subgraph SAIDA["Saída"]
        UART["Serial / UART\n(Estação Solo)"]
        LED["LED de Status + Resistor\n(Indicação de TX / Alerta)"]
    end

    BAT --> ADC
    TEMP --> ADC
    ADC --> FSM
    FSM --> CHK
    CHK --> UART
    FSM --> LED
```

---

## O que foi implementado

* **Máquina de estados (FSM):** divide o ciclo de execução em `BOOT`, `READ_SENSORS`, `PACK_TELEMETRY`, `TRANSMIT` e `LOW_POWER`.
* **Pacote de telemetria em C (`struct`):**
  * `header` (`0xAA`): byte de sincronismo.
  * `uptime_ms`: tempo decorrido desde a inicialização.
  * `tensao_bateria`: leitura analógica convertida para faixa de bateria Li-Ion (0 a 4.2V).
  * `temp_interna`: leitura simulada de -20°C a +60°C.
  * `alerta_bateria`: muda para `1` quando a tensão cai abaixo de 3.3V.
  * `checksum`: verificação simples de integridade (XOR).
* **Hardware simulado:** uso de resistor em série no LED de status, seguindo a prática de proteção de corrente de um circuito físico.

---

## Exemplo de saída (Monitor Serial)

```text
[OBC] Inicializando subsistemas...
PKT|HDR:0xAA|T:2102 ms|BAT:3.72V|TEMP:24.5C|ALRT:0|CHK:0x3F
PKT|HDR:0xAA|T:4205 ms|BAT:2.85V|TEMP:24.5C|ALRT:1|CHK:0x1A
```

---

## Ferramentas e próximos passos

* **Linguagem:** C (`struct`, ponteiros, `enum` e operações bit a bit)
* **Plataforma / Simulador:** ESP32 no Wokwi
* **O que pretendo adicionar:**
  - [ ] Esquemático elétrico do módulo no KiCAD
  - [ ] Simulação da parte de alimentação no LTspice
  - [ ] Bloco de CRC ou UART em VHDL

---

## Autora

**Sophia Naves** — Graduanda em Engenharia da Computação (UNIVESP).
