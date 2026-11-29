# Pavi ECU Telemetry Protocol v1 — proposta PC1

O PC1 ainda roda em memória local, mas todos os campos foram nomeados como sinais de protocolo para evitar acoplamento com a tela.

## Frame rápido — 50 Hz

| Campo | Tipo futuro | Unidade |
|---|---:|---:|
| sequence | uint16 | contador |
| rpm | uint16 | rpm |
| map_kpa_x10 | uint16 | 0,1 kPa |
| tps_x10 | uint16 | 0,1% |
| lambda_x1000 | uint16 | 0,001 λ |
| coolant_c_x10 | int16 | 0,1 °C |
| iat_c_x10 | int16 | 0,1 °C |
| battery_mv | uint16 | mV |
| speed_x10 | uint16 | 0,1 km/h |
| gear | uint8 | 0=N |
| status_bits | uint16 | flags |
| cut_reason | uint8 | enum |
| crc16 | uint16 | CRC-16/CCITT |

## Frame de engenharia — 20 Hz

Inclui pulso de injeção, duty, avanço, dwell, lenta, boost PWM, carga calculada e tempo de loop.

## Regras de segurança

1. A perda de telemetria nunca desliga o controle crítico.
2. A tela nunca escreve diretamente em pinos de injeção ou ignição.
3. Alterações de calibração exigirão validação de faixa, CRC e confirmação de commit.
4. O Mega deverá continuar controlando o motor com ESP32, tablet ou PC desconectados.
