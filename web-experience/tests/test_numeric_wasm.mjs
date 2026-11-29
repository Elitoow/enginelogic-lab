import fs from 'node:fs/promises';
import assert from 'node:assert/strict';

const parse = (v) => v === 'nan' ? NaN : v === 'inf' ? Infinity : v === '-inf' ? -Infinity : Number(v);
const rows = (await fs.readFile(new URL('../../tests/numeric_vectors.csv', import.meta.url), 'utf8')).trim().split(/\r?\n/).slice(1).map(line => {
  const [name, dt, rpm, map, tps, coolant, iat, battery, lambda, speed, gear, ignition, cranking, clutch, launch, sensor_fault] = line.split(',');
  return {name, dt:parse(dt), rpm:parse(rpm), map:parse(map), tps:parse(tps), coolant:parse(coolant), iat:parse(iat), battery:parse(battery), lambda:parse(lambda), speed:parse(speed), gear:Number(gear), ignition:Number(ignition), cranking:Number(cranking), clutch:Number(clutch), launch:Number(launch), sensor_fault:Number(sensor_fault)};
});
const wasm = await fs.readFile(new URL('../dist/pavi_ecu_experience.wasm', import.meta.url));
const {instance} = await WebAssembly.instantiate(wasm, {});
const e = instance.exports;
const step = v => e.pavi_experience_step(v.dt,v.rpm,v.map,v.tps,v.coolant,v.iat,v.battery,v.lambda,v.speed,v.gear,v.ignition,v.cranking,v.clutch,v.launch,v.sensor_fault);
const reasonFor = name => name.startsWith('dt_') && !['dt_zero','dt_max'].includes(name) ? 8 : name === 'sensor_fault' ? 5 : name === 'bounds_low' ? 1 : name === 'bounds_high' ? 4 : ['valid','valid_recovery','dt_zero','dt_max'].includes(name) ? 0 : 7;
const finite = [e.pavi_get_pulse_ms,e.pavi_get_duty_pct,e.pavi_get_advance_deg,e.pavi_get_dwell_ms,e.pavi_get_idle_pct,e.pavi_get_boost_pwm_pct,e.pavi_get_calculated_load_pct];
const data = rows.map(v => {
  e.pavi_experience_reset();
  step(v);
  const expected = reasonFor(v.name);
  assert.equal(e.pavi_get_cut_reason(), expected, `${v.name}: diagnosis`);
  const floats = finite.map(get => get());
  assert.ok(floats.every(Number.isFinite), `${v.name}: output finite`);
  if (expected === 7 || expected === 8) {
    assert.deepEqual(floats, [0,0,0,0,0,0,0], `${v.name}: fail-closed numeric outputs`);
    assert.equal(e.pavi_get_warning(), 1, `${v.name}: warning`);
    assert.equal(e.pavi_get_fuel_pump(),0,`${v.name}: fuel pump disabled`);
    assert.equal(e.pavi_get_fan(),0,`${v.name}: fan disabled`);
    assert.equal(e.pavi_get_injectors_enabled(),0,`${v.name}: injectors disabled`);
    assert.equal(e.pavi_get_ignition_enabled(),0,`${v.name}: ignition disabled`);
    assert.equal(e.pavi_get_launch_active(),0,`${v.name}: launch inactive`);
    assert.equal(e.pavi_get_loop_counter_low(), 0, `${v.name}: runtime unchanged`);
    assert.equal(e.pavi_get_ignition_on_seconds(), 0, `${v.name}: time unchanged`);
  }
  const vals = [v.name,e.pavi_get_cut_reason(),...floats,e.pavi_get_fuel_pump(),e.pavi_get_fan(),e.pavi_get_injectors_enabled(),e.pavi_get_ignition_enabled(),e.pavi_get_launch_active(),e.pavi_get_warning(),e.pavi_get_fan_latched(),e.pavi_get_fuel_pump_prime(),e.pavi_get_ignition_on_seconds(),e.pavi_get_loop_counter_low()];
  return vals.join(',');
});

// Invalid input must leave live state unchanged; a following valid call recovers.
e.pavi_experience_reset();
const valid = rows.find(x => x.name === 'valid');
step(valid);
const before = [e.pavi_get_fan_latched(),e.pavi_get_fuel_pump_prime(),e.pavi_get_ignition_on_seconds(),e.pavi_get_loop_counter_low()];
step({...valid,dt:NaN});
assert.equal(e.pavi_get_cut_reason(),8);
assert.deepEqual([e.pavi_get_fan_latched(),e.pavi_get_fuel_pump_prime(),e.pavi_get_ignition_on_seconds(),e.pavi_get_loop_counter_low()],before);
step(valid);
assert.equal(e.pavi_get_cut_reason(),0);
const beforeTps = [e.pavi_get_fan_latched(),e.pavi_get_fuel_pump_prime(),e.pavi_get_ignition_on_seconds(),e.pavi_get_loop_counter_low()];
step({...valid,tps:NaN});
assert.equal(e.pavi_get_cut_reason(),7);
assert.deepEqual([e.pavi_get_fan_latched(),e.pavi_get_fuel_pump_prime(),e.pavi_get_ignition_on_seconds(),e.pavi_get_loop_counter_low()],beforeTps);

step(valid);
assert.equal(e.pavi_get_cut_reason(),0);
assert.equal(e.pavi_get_warning(),0);
assert.equal(e.pavi_get_injectors_enabled(),1);
// Consecutive failures preserve a live runtime; one valid call recovers.
e.pavi_experience_reset();
step(valid);
const stable = [e.pavi_get_fan_latched(),e.pavi_get_fuel_pump_prime(),e.pavi_get_ignition_on_seconds(),e.pavi_get_loop_counter_low()];
for (const bad of [{...valid,dt:NaN},{...valid,tps:NaN},{...valid,rpm:Infinity},{...valid,dt:-0.01}]) {
  step(bad);
  assert.ok([7,8].includes(e.pavi_get_cut_reason()));
  assert.deepEqual([e.pavi_get_fan_latched(),e.pavi_get_fuel_pump_prime(),e.pavi_get_ignition_on_seconds(),e.pavi_get_loop_counter_low()],stable);
  assert.equal(e.pavi_get_warning(),1);
}
step(valid);
assert.equal(e.pavi_get_cut_reason(),0);
assert.equal(e.pavi_get_loop_counter_low(),stable[3]+1);
assert.equal(e.pavi_get_warning(),0);
assert.equal(e.pavi_get_injectors_enabled(),1);
e.pavi_experience_reset();
assert.equal(e.pavi_get_loop_counter_low(),0);
assert.equal(e.pavi_get_ignition_on_seconds(),0);
assert.equal(e.pavi_get_fan_latched(),0);
assert.equal(e.pavi_get_fuel_pump_prime(),0);
console.log(`SEQUENCE_RECOVERY=PASS invalid=4 valid_recovery=1 reset=PASS`);
console.log(data.join('\n'));
console.log(`NUMERIC_INTEGRITY_WASM=PASS vectors=${rows.length} recovery=PASS`);
