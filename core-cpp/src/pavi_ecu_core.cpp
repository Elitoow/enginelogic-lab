#include "pavi_ecu_core.hpp"
#include "pavi_ecu_shared_core.h"

#include <cstddef>

namespace pavi::ecu {
namespace {

PaviEcuCalibration to_shared(const Calibration& c) {
    PaviEcuCalibration out{};
    for (std::size_t i = 0; i < kRpmBins; ++i) out.rpm_axis[i] = c.rpm_axis[i];
    for (std::size_t i = 0; i < kLoadBins; ++i) out.load_axis[i] = c.load_axis[i];
    for (std::size_t r = 0; r < kRpmBins; ++r) {
        for (std::size_t l = 0; l < kLoadBins; ++l) {
            out.ve_table[r][l] = c.ve_table[r][l];
            out.ignition_table[r][l] = c.ignition_table[r][l];
        }
    }
    out.injector_flow_cc_min = c.injector_flow_cc_min;
    out.engine_displacement_l = c.engine_displacement_l;
    out.cylinders = c.cylinders;
    out.stoich_afr = c.stoich_afr;
    out.rev_limit_rpm = c.rev_limit_rpm;
    out.launch_limit_rpm = c.launch_limit_rpm;
    out.overboost_kpa = c.overboost_kpa;
    out.fan_on_c = c.fan_on_c;
    out.fan_off_c = c.fan_off_c;
    out.min_battery_v = c.min_battery_v;
    return out;
}

PaviEcuInputs to_shared(const SensorInputs& in) {
    PaviEcuInputs out{};
    out.rpm = in.rpm;
    out.map_kpa = in.map_kpa;
    out.tps_pct = in.tps_pct;
    out.coolant_c = in.coolant_c;
    out.iat_c = in.iat_c;
    out.battery_v = in.battery_v;
    out.lambda_value = in.lambda;
    out.vehicle_kph = in.vehicle_kph;
    out.gear = in.gear;
    out.ignition_on = static_cast<std::uint8_t>(in.ignition_on);
    out.cranking = static_cast<std::uint8_t>(in.cranking);
    out.clutch = static_cast<std::uint8_t>(in.clutch);
    out.launch_request = static_cast<std::uint8_t>(in.launch_request);
    out.sensor_fault = static_cast<std::uint8_t>(in.sensor_fault);
    return out;
}

CutReason from_shared(PaviEcuCutReason reason) {
    return static_cast<CutReason>(static_cast<std::uint8_t>(reason));
}

}  // namespace

Calibration make_default_calibration() {
    PaviEcuCalibration shared{};
    pavi_ecu_default_calibration(&shared);
    Calibration c;
    for (std::size_t i = 0; i < kRpmBins; ++i) c.rpm_axis[i] = shared.rpm_axis[i];
    for (std::size_t i = 0; i < kLoadBins; ++i) c.load_axis[i] = shared.load_axis[i];
    for (std::size_t r = 0; r < kRpmBins; ++r) {
        for (std::size_t l = 0; l < kLoadBins; ++l) {
            c.ve_table[r][l] = shared.ve_table[r][l];
            c.ignition_table[r][l] = shared.ignition_table[r][l];
        }
    }
    c.injector_flow_cc_min = shared.injector_flow_cc_min;
    c.engine_displacement_l = shared.engine_displacement_l;
    c.cylinders = shared.cylinders;
    c.stoich_afr = shared.stoich_afr;
    c.rev_limit_rpm = shared.rev_limit_rpm;
    c.launch_limit_rpm = shared.launch_limit_rpm;
    c.overboost_kpa = shared.overboost_kpa;
    c.fan_on_c = shared.fan_on_c;
    c.fan_off_c = shared.fan_off_c;
    c.min_battery_v = shared.min_battery_v;
    return c;
}

ControlOutputs step(const Calibration& calibration,
                    RuntimeState& runtime,
                    const SensorInputs& inputs,
                    float dt_seconds) {
    const PaviEcuCalibration shared_cal = to_shared(calibration);
    const PaviEcuInputs shared_inputs = to_shared(inputs);
    PaviEcuRuntime shared_runtime{};
    shared_runtime.fan_latched = static_cast<std::uint8_t>(runtime.fan_latched);
    shared_runtime.fuel_pump_prime = static_cast<std::uint8_t>(runtime.fuel_pump_prime);
    shared_runtime.ignition_on_seconds = runtime.ignition_on_seconds;
    shared_runtime.loop_counter = runtime.loop_counter;
    PaviEcuOutputs shared_outputs{};

    pavi_ecu_step(&shared_cal, &shared_runtime, &shared_inputs, dt_seconds, &shared_outputs);

    runtime.fan_latched = shared_runtime.fan_latched != 0;
    runtime.fuel_pump_prime = shared_runtime.fuel_pump_prime != 0;
    runtime.ignition_on_seconds = shared_runtime.ignition_on_seconds;
    runtime.loop_counter = shared_runtime.loop_counter;

    ControlOutputs out;
    out.injector_pulse_ms = shared_outputs.injector_pulse_ms;
    out.injector_duty_pct = shared_outputs.injector_duty_pct;
    out.ignition_advance_deg = shared_outputs.ignition_advance_deg;
    out.dwell_ms = shared_outputs.dwell_ms;
    out.idle_command_pct = shared_outputs.idle_command_pct;
    out.boost_pwm_pct = shared_outputs.boost_pwm_pct;
    out.calculated_load_pct = shared_outputs.calculated_load_pct;
    out.fuel_pump = shared_outputs.fuel_pump != 0;
    out.fan = shared_outputs.fan != 0;
    out.injectors_enabled = shared_outputs.injectors_enabled != 0;
    out.ignition_enabled = shared_outputs.ignition_enabled != 0;
    out.launch_active = shared_outputs.launch_active != 0;
    out.warning = shared_outputs.warning != 0;
    out.cut_reason = from_shared(shared_outputs.cut_reason);
    return out;
}

const char* cut_reason_text(CutReason reason) {
    return pavi_ecu_cut_reason_text(static_cast<PaviEcuCutReason>(static_cast<std::uint8_t>(reason)));
}

}  // namespace pavi::ecu
