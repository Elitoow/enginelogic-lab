# Contrato numérico do núcleo compartilhado

Este contrato vale para shared-core C99, wrapper C++17 e módulo WASM quando compilado do mesmo source. Rejeição é determinística: prioridade do diagnóstico é dt, calibração, estado, entrada. Para entradas rejeitadas, a runtime inteira fica inalterada; todos os floats e saídas de atuação são 0, atuadores booleanos são false, warning=true e cut_reason recebe o diagnóstico. O chamador pode corrigir a origem e chamar step outra vez; não há latch de falha. O próximo step válido prossegue do estado anterior preservado. A contagem de loops só avança em chamadas válidas.

## dt

- Permitido: finito em [0, 0.25] segundos. Zero é uma chamada válida sem avanço de relógio; valores negativos, NaN, ±Inf e >0.25 recebem INVALID_DT (8).

## Entradas float

| Campo | Faixa permitida | Diagnóstico em NaN/Inf/fora da faixa |
|---|---:|---|
| rpm | 0..20.000 rpm | INVALID_INPUT (7) |
| map_kpa | 0..500 kPa | INVALID_INPUT (7) |
| tps_pct | 0..100% | INVALID_INPUT (7) |
| coolant_c | -80..200 °C | INVALID_INPUT (7) |
| iat_c | -80..200 °C | INVALID_INPUT (7) |
| battery_v | 0..24 V | INVALID_INPUT (7); valores válidos abaixo do limiar calibrado seguem LOW_BATTERY histórico |
| lambda_value | 0.2..2.0 lambda | INVALID_INPUT (7) |
| vehicle_kph | 0..500 km/h | INVALID_INPUT (7) |

gear aceita inteiro 0..6. ignition_on, cranking, clutch, launch_request e sensor_fault aceitam somente 0/1 no C; no wrapper WASM argumentos inteiros fora desse conjunto são convertidos para um sentinel inválido e rejeitados. sensor_fault=1, em si, mantém o diagnóstico histórico SENSOR_FAULT (5).

## Calibração float

RPM axis: finito, 0..20.000 e estritamente crescente. MAP axis: finito, 0..500 e estritamente crescente. VE: 0..200. Avanço: -30..60 graus. Vazão de injetor: 50..2000 cc/min. Cilindros: 1..16. Deslocamento: 0.1..20 L. AFR estequiométrico: 5..30. Rev limit: (0..20.000]. Launch limit: (0..rev limit]. Overboost: (0..500] kPa. Fan on/off: -40..150 °C e off <= on. Tensão mínima: 0..24 V. Float não finito, eixo não monotônico, valor fora da faixa ou relação incoerente retorna INVALID_CALIBRATION (9).

## Runtime e saídas

Runtime só aceita fan_latched/fuel_pump_prime 0/1 e ignition_on_seconds finito em [0, 1e9]. Estado inválido resulta em INVALID_STATE (10), sem alteração. Depois do cálculo, todos os floats de saída são verificados; falha retorna INVALID_OUTPUT (11), restaura snapshot da runtime e zera as saídas. Os testes não conseguiram provocar INVALID_OUTPUT dentro dos limites validados; essa ramificação é defesa adicional.

Valores históricos válidos usam as mesmas fórmulas. Negativos de dt antes eram clampados para zero; agora são rejeitados deliberadamente. As faixas físicas são limites de integridade de software para o protótipo, não especificações validadas de sensor ou motor.
