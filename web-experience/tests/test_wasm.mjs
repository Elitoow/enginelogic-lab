import fs from 'node:fs/promises';
import assert from 'node:assert/strict';

const bytes = await fs.readFile(new URL('../dist/pavi_ecu_experience.wasm', import.meta.url));
const { instance } = await WebAssembly.instantiate(bytes, {});
const e = instance.exports;
e.pavi_experience_reset();

const step = (values = {}) => e.pavi_experience_step(
  values.dt ?? 0.01, values.rpm ?? 0, values.map ?? 100, values.tps ?? 0,
  values.coolant ?? 25, values.iat ?? 25, values.battery ?? 12.6, values.lambda ?? 1,
  values.speed ?? 0, values.gear ?? 0, values.ignition ?? 0, values.cranking ?? 0,
  values.clutch ?? 0, values.launch ?? 0, values.sensorFault ?? 0,
);

step();
assert.equal(e.pavi_get_cut_reason(), 1);
assert.equal(e.pavi_get_fuel_pump(), 0);

step({ ignition: 1 });
assert.equal(e.pavi_get_fuel_pump(), 1);

step({ ignition: 1, cranking: 1, rpm: 280 });
assert.equal(e.pavi_get_injectors_enabled(), 1);
assert.equal(e.pavi_get_ignition_enabled(), 1);

step({ ignition: 1, rpm: 3000, map: 150, tps: 75, coolant: 90, battery: 13.8 });
assert.equal(e.pavi_get_cut_reason(), 0);
assert.ok(e.pavi_get_pulse_ms() > 1);
assert.ok(e.pavi_get_advance_deg() > 0);

step({ ignition: 1, rpm: 3000, map: 230, tps: 75 });
assert.equal(e.pavi_get_cut_reason(), 4);
assert.equal(e.pavi_get_injectors_enabled(), 0);

step({ ignition: 1, rpm: 4050, map: 100, clutch: 1, launch: 1 });
assert.equal(e.pavi_get_cut_reason(), 3);
assert.equal(e.pavi_get_launch_active(), 1);

console.log('PAVI ECU Experience WASM tests: PASS');
console.log(`loops=${e.pavi_get_loop_counter_low()}`);
