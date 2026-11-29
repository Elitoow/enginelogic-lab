'use strict';

const byId = (id) => document.getElementById(id);
const fmt = (value, digits = 0) => Number(value).toLocaleString('pt-BR', {
  minimumFractionDigits: digits,
  maximumFractionDigits: digits,
});
const clamp = (value, min, max) => Math.max(min, Math.min(max, value));
const lerp = (a, b, t) => a + ((b - a) * clamp(t, 0, 1));

const CUT_TEXT = [
  'NENHUM', 'CHAVE DESLIGADA', 'LIMITADOR DE RPM', 'CORTE DE LAUNCH',
  'OVERBOOST', 'FALHA DE SENSOR', 'BAIXA TENSÃO', 'ENTRADA INVÁLIDA', 'DT INVÁLIDO',
  'CALIBRAÇÃO INVÁLIDA', 'ESTADO INVÁLIDO', 'SAÍDA INVÁLIDA',
];

const ui = {
  coreStatus: byId('coreStatus'), ignitionButton: byId('ignitionButton'), startButton: byId('startButton'),
  tpsInput: byId('tpsInput'), loadInput: byId('loadInput'), gearInput: byId('gearInput'),
  clutchInput: byId('clutchInput'), launchInput: byId('launchInput'),
  overboostInput: byId('overboostInput'), sensorFaultInput: byId('sensorFaultInput'),
  tpsOutput: byId('tpsOutput'), loadOutput: byId('loadOutput'), rpmRing: byId('rpmRing'),
  rpmValue: byId('rpmValue'), statusStrip: byId('statusStrip'), boostValue: byId('boostValue'),
  tpsValue: byId('tpsValue'), afrValue: byId('afrValue'), mapValue: byId('mapValue'),
  coolantValue: byId('coolantValue'), batteryValue: byId('batteryValue'), speedValue: byId('speedValue'),
  gearValue: byId('gearValue'), pulseValue: byId('pulseValue'), dutyValue: byId('dutyValue'),
  advanceValue: byId('advanceValue'), dwellValue: byId('dwellValue'), idleValue: byId('idleValue'),
  boostPwmValue: byId('boostPwmValue'), cutValue: byId('cutValue'), loopValue: byId('loopValue'),
};

const engine = {
  ignition: false, running: false, crankUntil: 0, rpm: 0, mapKpa: 100, coolantC: 25,
  iatC: 25, batteryV: 12.6, lambda: 1, speedKph: 0, lastTime: performance.now(),
};

let ecu = null;
let lastTelemetryDispatch = 0;

function readOutputs() {
  return {
    pulseMs: ecu.pavi_get_pulse_ms(), dutyPct: ecu.pavi_get_duty_pct(),
    advanceDeg: ecu.pavi_get_advance_deg(), dwellMs: ecu.pavi_get_dwell_ms(),
    idlePct: ecu.pavi_get_idle_pct(), boostPwmPct: ecu.pavi_get_boost_pwm_pct(),
    pump: Boolean(ecu.pavi_get_fuel_pump()), fan: Boolean(ecu.pavi_get_fan()),
    injectors: Boolean(ecu.pavi_get_injectors_enabled()), ignition: Boolean(ecu.pavi_get_ignition_enabled()),
    launch: Boolean(ecu.pavi_get_launch_active()), warning: Boolean(ecu.pavi_get_warning()),
    cutReason: ecu.pavi_get_cut_reason(), loopCounter: ecu.pavi_get_loop_counter_low(),
  };
}

function simulateEngine(dt, controls, outputs, nowMs) {
  const cranking = nowMs < engine.crankUntil;
  if (!engine.ignition) {
    engine.running = false;
    engine.rpm = lerp(engine.rpm, 0, dt * 5);
    engine.speedKph = lerp(engine.speedKph, 0, dt * 1.3);
    engine.mapKpa = lerp(engine.mapKpa, 100, dt * 4);
    return cranking;
  }

  if (cranking && !engine.running) {
    engine.rpm = lerp(engine.rpm, 280, dt * 8);
    if ((engine.crankUntil - nowMs) < 450 && !controls.sensorFault) engine.running = true;
  }

  if (engine.running) {
    const neutral = controls.gear === 0 || controls.clutch;
    let targetRpm = neutral
      ? 850 + (controls.tps * 63)
      : 900 + (controls.tps * 58) - (controls.load * 10);
    targetRpm = clamp(targetRpm, 700, 7800);
    if (outputs.launch && targetRpm > 4000) targetRpm = 4000 + (Math.random() * 130 - 60);
    if (outputs.cutReason === 2 || outputs.cutReason === 3) targetRpm -= 700;
    if ([4, 5, 6, 7, 8, 9, 10, 11].includes(outputs.cutReason)) targetRpm = 700;
    engine.rpm = lerp(engine.rpm, targetRpm, dt * (targetRpm > engine.rpm ? 2.6 : 4.2));

    if (controls.gear > 0 && !controls.clutch) {
      const ratios = [0, 3.2, 2.05, 1.42, 1.08, 0.86, 0.72];
      engine.speedKph = lerp(engine.speedKph, engine.rpm / (ratios[controls.gear] * 42), dt * 2.2);
    } else {
      engine.speedKph = lerp(engine.speedKph, 0, dt * 0.45);
    }

    const boostFactor = clamp((engine.rpm - 1700) / 3300, 0, 1);
    let mapTarget = 38 + (controls.tps * 0.60) + (boostFactor * controls.tps * 0.92);
    if (controls.overboost) mapTarget = 238;
    engine.mapKpa = lerp(engine.mapKpa, clamp(mapTarget, 25, 245), dt * 4.5);

    let lambdaTarget = engine.mapKpa > 110 ? 0.82 + ((100 - controls.tps) * 0.0014)
      : controls.tps < 8 ? 1.02 : 0.96;
    if (controls.sensorFault) lambdaTarget = 1.45;
    engine.lambda = lerp(engine.lambda, lambdaTarget, dt * 3.2);

    let heatTarget = 82 + (controls.load * 0.18) + ((engine.mapKpa - 100) * 0.035);
    if (outputs.fan) heatTarget -= 13;
    engine.coolantC = lerp(engine.coolantC, heatTarget, dt * 0.035);
    if (engine.rpm < 520 && !cranking) engine.running = false;
  } else if (!cranking) {
    engine.rpm = lerp(engine.rpm, 0, dt * 5);
    engine.mapKpa = lerp(engine.mapKpa, 100, dt * 4);
  }
  return cranking;
}

function controlsSnapshot() {
  return {
    tps: Number(ui.tpsInput.value), load: Number(ui.loadInput.value), gear: Number(ui.gearInput.value),
    clutch: ui.clutchInput.checked, launch: ui.launchInput.checked,
    overboost: ui.overboostInput.checked, sensorFault: ui.sensorFaultInput.checked,
  };
}

function updateIo(name, on) {
  document.querySelector(`[data-io="${name}"]`)?.classList.toggle('on', on);
}

function render(controls, outputs) {
  const boostBar = (engine.mapKpa - 100) / 100;
  const afr = engine.lambda * 14.7;
  const rpmSweep = clamp(engine.rpm / 8000, 0, 1) * 270;
  const activeColor = engine.rpm >= 6800 ? '#e1262f' : '#4696ff';
  ui.rpmRing.style.background = `conic-gradient(from 225deg, ${activeColor} 0deg, ${activeColor} ${rpmSweep}deg, #30343d ${rpmSweep}deg, #30343d 270deg, transparent 270deg)`;
  ui.rpmValue.textContent = Math.round(engine.rpm);
  ui.boostValue.textContent = `${boostBar >= 0 ? '+' : ''}${fmt(boostBar, 2)} bar`;
  ui.tpsValue.textContent = `${fmt(controls.tps)} %`;
  ui.afrValue.textContent = fmt(afr, 1);
  ui.mapValue.textContent = `${fmt(engine.mapKpa)} kPa`;
  ui.coolantValue.textContent = `${fmt(engine.coolantC)} °C`;
  ui.batteryValue.textContent = `${fmt(engine.batteryV, 1)} V`;
  ui.speedValue.textContent = `${fmt(engine.speedKph)} km/h`;
  ui.gearValue.textContent = controls.gear === 0 ? 'N' : String(controls.gear);
  ui.tpsOutput.value = `${controls.tps}%`;
  ui.loadOutput.value = `${controls.load}%`;
  ui.ignitionButton.textContent = engine.ignition ? 'DESLIGAR CHAVE' : 'LIGAR CHAVE';

  let status = 'SISTEMA DESLIGADO';
  let statusColor = '#9298a4';
  if (outputs.warning) { status = CUT_TEXT[outputs.cutReason] ?? 'AVISO'; statusColor = '#e1262f'; }
  else if (engine.running) { status = 'MOTOR EM FUNCIONAMENTO'; statusColor = '#38c673'; }
  else if (engine.ignition) { status = 'CHAVE LIGADA'; statusColor = '#f6ae2d'; }
  ui.statusStrip.textContent = status;
  ui.statusStrip.style.color = statusColor;

  ui.pulseValue.textContent = `${fmt(outputs.pulseMs, 3)} ms`;
  ui.dutyValue.textContent = `${fmt(outputs.dutyPct, 1)} %`;
  ui.advanceValue.textContent = `${fmt(outputs.advanceDeg, 1)}°`;
  ui.dwellValue.textContent = `${fmt(outputs.dwellMs, 2)} ms`;
  ui.idleValue.textContent = `${fmt(outputs.idlePct, 1)} %`;
  ui.boostPwmValue.textContent = `${fmt(outputs.boostPwmPct, 1)} %`;
  ui.cutValue.textContent = CUT_TEXT[outputs.cutReason] ?? 'DESCONHECIDO';
  ui.loopValue.textContent = String(outputs.loopCounter);

  updateIo('pump', outputs.pump); updateIo('inj', outputs.injectors); updateIo('ign', outputs.ignition);
  updateIo('fan', outputs.fan); updateIo('boost', outputs.boostPwmPct > 0); updateIo('launch', outputs.launch);
}

function frame(nowMs) {
  const dt = clamp((nowMs - engine.lastTime) / 1000, 0.001, 0.1);
  engine.lastTime = nowMs;
  const controls = controlsSnapshot();
  let outputs = readOutputs();
  const cranking = simulateEngine(dt, controls, outputs, nowMs);
  ecu.pavi_experience_step(
    dt, engine.rpm, engine.mapKpa, controls.tps, engine.coolantC, engine.iatC,
    engine.batteryV, engine.lambda, engine.speedKph, controls.gear,
    engine.ignition ? 1 : 0, cranking ? 1 : 0, controls.clutch ? 1 : 0,
    controls.launch ? 1 : 0, controls.sensorFault ? 1 : 0,
  );
  outputs = readOutputs();
  render(controls, outputs);

  if (nowMs - lastTelemetryDispatch >= 33) {
    lastTelemetryDispatch = nowMs;
    window.dispatchEvent(new CustomEvent('pavi-ecu-telemetry', { detail: {
      rpm: engine.rpm, mapKpa: engine.mapKpa, tpsPct: controls.tps, lambda: engine.lambda,
      speedKph: engine.speedKph, gear: controls.gear, cutReason: outputs.cutReason,
      ignitionAdvanceDeg: outputs.advanceDeg, injectorPulseMs: outputs.pulseMs,
    }}));
  }
  requestAnimationFrame(frame);
}

async function boot() {
  const response = await fetch('pavi_ecu_experience.wasm');
  if (!response.ok) throw new Error(`Falha ao carregar WASM: HTTP ${response.status}`);
  const bytes = await response.arrayBuffer();
  const instance = await WebAssembly.instantiate(bytes, {});
  ecu = instance.instance.exports;
  ecu.pavi_experience_reset();
  ui.coreStatus.textContent = 'SHARED CORE v0.2 | WASM ATIVO';
  ui.coreStatus.style.color = '#38c673';
  requestAnimationFrame(frame);
}

ui.ignitionButton.addEventListener('click', () => {
  engine.ignition = !engine.ignition;
  if (!engine.ignition) { engine.running = false; engine.crankUntil = 0; ecu?.pavi_experience_reset(); }
});
ui.startButton.addEventListener('click', () => {
  if (engine.ignition) engine.crankUntil = performance.now() + 1000;
});

boot().catch((error) => {
  console.error(error);
  ui.coreStatus.textContent = 'ERRO AO CARREGAR NÚCLEO WASM';
  ui.coreStatus.style.color = '#e1262f';
  ui.statusStrip.textContent = 'ABRA POR UM SERVIDOR HTTP/HTTPS';
  ui.statusStrip.style.color = '#e1262f';
});
