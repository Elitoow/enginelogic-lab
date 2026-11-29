#include "pavi_ecu_shared_core.h"

static float pavi_min(float a, float b) { return a < b ? a : b; }
static float pavi_max(float a, float b) { return a > b ? a : b; }
static float pavi_clamp(float value, float low, float high) {
    return pavi_max(low, pavi_min(value, high));
}
static int pavi_is_finite(float value) {
    return value == value && value < 3.4028234e38f && value > -3.4028234e38f;
}
static uint32_t pavi_lower_index(const float* axis, uint32_t count, float value) {
    uint32_t i;
    if (value <= axis[0]) return 0;
    for (i = 0; i + 1U < count; ++i) {
        if (value <= axis[i + 1U]) return i;
    }
    return count - 2U;
}
static float pavi_bilinear(const PaviEcuCalibration* c,
                           const float table[PAVI_ECU_RPM_BINS][PAVI_ECU_LOAD_BINS],
                           float rpm,
                           float load) {
    const uint32_t ri = pavi_lower_index(c->rpm_axis, PAVI_ECU_RPM_BINS, rpm);
    const uint32_t li = pavi_lower_index(c->load_axis, PAVI_ECU_LOAD_BINS, load);
    const float r0 = c->rpm_axis[ri];
    const float r1 = c->rpm_axis[ri + 1U];
    const float l0 = c->load_axis[li];
    const float l1 = c->load_axis[li + 1U];
    const float rf = pavi_clamp((rpm - r0) / pavi_max(1.0f, r1 - r0), 0.0f, 1.0f);
    const float lf = pavi_clamp((load - l0) / pavi_max(1.0f, l1 - l0), 0.0f, 1.0f);
    const float a = table[ri][li] + (table[ri + 1U][li] - table[ri][li]) * rf;
    const float b = table[ri][li + 1U] + (table[ri + 1U][li + 1U] - table[ri][li + 1U]) * rf;
    return a + (b - a) * lf;
}

void pavi_ecu_default_calibration(PaviEcuCalibration* c) {
    static const float rpm_axis[PAVI_ECU_RPM_BINS] = {800, 1500, 2500, 3500, 4500, 5500, 6500, 7500};
    static const float load_axis[PAVI_ECU_LOAD_BINS] = {30, 50, 70, 90, 110, 140, 180, 220};
    uint32_t r;
    uint32_t l;
    if (!c) return;
    for (r = 0; r < PAVI_ECU_RPM_BINS; ++r) c->rpm_axis[r] = rpm_axis[r];
    for (l = 0; l < PAVI_ECU_LOAD_BINS; ++l) c->load_axis[l] = load_axis[l];
    for (r = 0; r < PAVI_ECU_RPM_BINS; ++r) {
        for (l = 0; l < PAVI_ECU_LOAD_BINS; ++l) {
            const float rpm_shape = (float)r * 1.5f;
            const float load_shape = (float)l * 4.0f;
            c->ve_table[r][l] = pavi_clamp(42.0f + rpm_shape + load_shape, 35.0f, 96.0f);
            c->ignition_table[r][l] = pavi_clamp(31.0f - (float)l * 2.8f - (float)r * 0.45f,
                                                  5.0f,
                                                  36.0f);
        }
    }
    c->injector_flow_cc_min = 440.0f;
    c->engine_displacement_l = 2.0f;
    c->cylinders = 4;
    c->stoich_afr = 14.7f;
    c->rev_limit_rpm = 7200.0f;
    c->launch_limit_rpm = 4000.0f;
    c->overboost_kpa = 220.0f;
    c->fan_on_c = 95.0f;
    c->fan_off_c = 90.0f;
    c->min_battery_v = 10.0f;
}

void pavi_ecu_reset_runtime(PaviEcuRuntime* runtime) {
    if (!runtime) return;
    runtime->fan_latched = 0;
    runtime->fuel_pump_prime = 0;
    runtime->ignition_on_seconds = 0.0f;
    runtime->loop_counter = 0;
}


static int pavi_valid_bool(uint8_t value) { return value <= 1U; }

static int pavi_valid_input(const PaviEcuInputs* in) {
    return pavi_is_finite(in->rpm) && in->rpm >= 0.0f && in->rpm <= 20000.0f &&
           pavi_is_finite(in->map_kpa) && in->map_kpa >= 0.0f && in->map_kpa <= 500.0f &&
           pavi_is_finite(in->tps_pct) && in->tps_pct >= 0.0f && in->tps_pct <= 100.0f &&
           pavi_is_finite(in->coolant_c) && in->coolant_c >= -80.0f && in->coolant_c <= 200.0f &&
           pavi_is_finite(in->iat_c) && in->iat_c >= -80.0f && in->iat_c <= 200.0f &&
           pavi_is_finite(in->battery_v) && in->battery_v >= 0.0f && in->battery_v <= 24.0f &&
           pavi_is_finite(in->lambda_value) && in->lambda_value >= 0.2f && in->lambda_value <= 2.0f &&
           pavi_is_finite(in->vehicle_kph) && in->vehicle_kph >= 0.0f && in->vehicle_kph <= 500.0f &&
           in->gear <= 6U && pavi_valid_bool(in->ignition_on) && pavi_valid_bool(in->cranking) &&
           pavi_valid_bool(in->clutch) && pavi_valid_bool(in->launch_request) &&
           pavi_valid_bool(in->sensor_fault);
}

static int pavi_valid_calibration(const PaviEcuCalibration* c) {
    uint32_t r, l;
    if (!pavi_is_finite(c->injector_flow_cc_min) || c->injector_flow_cc_min < 50.0f || c->injector_flow_cc_min > 2000.0f ||
        !pavi_is_finite(c->engine_displacement_l) || c->engine_displacement_l < 0.1f || c->engine_displacement_l > 20.0f ||
        c->cylinders == 0U || c->cylinders > 16U ||
        !pavi_is_finite(c->stoich_afr) || c->stoich_afr < 5.0f || c->stoich_afr > 30.0f ||
        !pavi_is_finite(c->rev_limit_rpm) || c->rev_limit_rpm <= 0.0f || c->rev_limit_rpm > 20000.0f ||
        !pavi_is_finite(c->launch_limit_rpm) || c->launch_limit_rpm <= 0.0f || c->launch_limit_rpm > c->rev_limit_rpm ||
        !pavi_is_finite(c->overboost_kpa) || c->overboost_kpa <= 0.0f || c->overboost_kpa > 500.0f ||
        !pavi_is_finite(c->fan_on_c) || c->fan_on_c < -40.0f || c->fan_on_c > 150.0f ||
        !pavi_is_finite(c->fan_off_c) || c->fan_off_c < -40.0f || c->fan_off_c > c->fan_on_c ||
        !pavi_is_finite(c->min_battery_v) || c->min_battery_v < 0.0f || c->min_battery_v > 24.0f) return 0;
    for (r = 0; r < PAVI_ECU_RPM_BINS; ++r) {
        if (!pavi_is_finite(c->rpm_axis[r]) || c->rpm_axis[r] < 0.0f || c->rpm_axis[r] > 20000.0f ||
            (r > 0U && c->rpm_axis[r] <= c->rpm_axis[r - 1U])) return 0;
    }
    for (l = 0; l < PAVI_ECU_LOAD_BINS; ++l) {
        if (!pavi_is_finite(c->load_axis[l]) || c->load_axis[l] < 0.0f || c->load_axis[l] > 500.0f ||
            (l > 0U && c->load_axis[l] <= c->load_axis[l - 1U])) return 0;
    }
    for (r = 0; r < PAVI_ECU_RPM_BINS; ++r) {
        for (l = 0; l < PAVI_ECU_LOAD_BINS; ++l) {
            if (!pavi_is_finite(c->ve_table[r][l]) || c->ve_table[r][l] < 0.0f || c->ve_table[r][l] > 200.0f ||
                !pavi_is_finite(c->ignition_table[r][l]) || c->ignition_table[r][l] < -30.0f || c->ignition_table[r][l] > 60.0f) return 0;
        }
    }
    return 1;
}

static int pavi_valid_runtime(const PaviEcuRuntime* runtime) {
    return runtime->fan_latched <= 1U && runtime->fuel_pump_prime <= 1U &&
           pavi_is_finite(runtime->ignition_on_seconds) && runtime->ignition_on_seconds >= 0.0f &&
           runtime->ignition_on_seconds <= 1000000000.0f;
}

static void pavi_fail_outputs(PaviEcuOutputs* out, PaviEcuCutReason reason) {
    out->injector_pulse_ms = 0.0f;
    out->injector_duty_pct = 0.0f;
    out->ignition_advance_deg = 0.0f;
    out->dwell_ms = 0.0f;
    out->idle_command_pct = 0.0f;
    out->boost_pwm_pct = 0.0f;
    out->calculated_load_pct = 0.0f;
    out->fuel_pump = 0U;
    out->fan = 0U;
    out->injectors_enabled = 0U;
    out->ignition_enabled = 0U;
    out->launch_active = 0U;
    out->warning = 1U;
    out->cut_reason = reason;
}

static int pavi_finite_outputs(const PaviEcuOutputs* out) {
    return pavi_is_finite(out->injector_pulse_ms) && pavi_is_finite(out->injector_duty_pct) &&
           pavi_is_finite(out->ignition_advance_deg) && pavi_is_finite(out->dwell_ms) &&
           pavi_is_finite(out->idle_command_pct) && pavi_is_finite(out->boost_pwm_pct) &&
           pavi_is_finite(out->calculated_load_pct);
}

void pavi_ecu_step(const PaviEcuCalibration* c,
                   PaviEcuRuntime* runtime,
                   const PaviEcuInputs* in,
                   float dt_seconds,
                   PaviEcuOutputs* out) {
    float ve;
    float warmup;
    float accel;
    float air_mass_factor;
    float displacement_factor;
    float injector_factor;
    float cycle_ms;
    uint8_t cut;
    PaviEcuRuntime runtime_before;
    if (!c || !runtime || !in || !out) return;

    out->injector_pulse_ms = 0.0f;
    out->injector_duty_pct = 0.0f;
    out->ignition_advance_deg = 0.0f;
    out->dwell_ms = 0.0f;
    out->idle_command_pct = 0.0f;
    out->boost_pwm_pct = 0.0f;
    out->calculated_load_pct = 0.0f;
    out->fuel_pump = 0U;
    out->fan = 0U;
    out->injectors_enabled = 0U;
    out->ignition_enabled = 0U;
    out->launch_active = 0U;
    out->warning = 0U;
    out->cut_reason = PAVI_ECU_CUT_NONE;
    if (!pavi_is_finite(dt_seconds) || dt_seconds < 0.0f || dt_seconds > PAVI_ECU_MAX_DT_SECONDS) {
        pavi_fail_outputs(out, PAVI_ECU_CUT_INVALID_DT);
        return;
    }
    if (!pavi_valid_calibration(c)) {
        pavi_fail_outputs(out, PAVI_ECU_CUT_INVALID_CALIBRATION);
        return;
    }
    if (!pavi_valid_runtime(runtime)) {
        pavi_fail_outputs(out, PAVI_ECU_CUT_INVALID_STATE);
        return;
    }
    if (!pavi_valid_input(in)) {
        pavi_fail_outputs(out, PAVI_ECU_CUT_INVALID_INPUT);
        return;
    }

    runtime_before = *runtime;
    runtime->loop_counter++;
    if (!in->ignition_on) {
        runtime->ignition_on_seconds = 0.0f;
        runtime->fuel_pump_prime = 0U;
        runtime->fan_latched = 0U;
        out->cut_reason = PAVI_ECU_CUT_IGNITION_OFF;
        return;
    }

    runtime->ignition_on_seconds += dt_seconds;
    runtime->fuel_pump_prime = runtime->ignition_on_seconds <= 2.0f ? 1U : 0U;
    out->fuel_pump = runtime->fuel_pump_prime || in->cranking || in->rpm > 250.0f;

    if (in->coolant_c >= c->fan_on_c) runtime->fan_latched = 1U;
    if (in->coolant_c <= c->fan_off_c) runtime->fan_latched = 0U;
    out->fan = runtime->fan_latched;

    out->calculated_load_pct = pavi_clamp((in->map_kpa / 100.0f) * 100.0f, 0.0f, 250.0f);
    out->launch_active = in->launch_request && in->clutch && in->vehicle_kph < 8.0f;

    if (in->sensor_fault) {
        out->cut_reason = PAVI_ECU_CUT_SENSOR_FAULT;
    } else if (in->battery_v < c->min_battery_v) {
        out->cut_reason = PAVI_ECU_CUT_LOW_BATTERY;
    } else if (in->map_kpa > c->overboost_kpa) {
        out->cut_reason = PAVI_ECU_CUT_OVERBOOST;
    } else if (out->launch_active && in->rpm >= c->launch_limit_rpm) {
        out->cut_reason = PAVI_ECU_CUT_LAUNCH_LIMIT;
    } else if (in->rpm >= c->rev_limit_rpm) {
        out->cut_reason = PAVI_ECU_CUT_REV_LIMIT;
    }

    ve = pavi_bilinear(c, c->ve_table, in->rpm, in->map_kpa);
    out->ignition_advance_deg = pavi_bilinear(c, c->ignition_table, in->rpm, in->map_kpa);
    warmup = in->coolant_c < 20.0f ? 1.25f : (in->coolant_c < 60.0f ? 1.10f : 1.0f);
    accel = in->tps_pct > 70.0f ? 1.06f : 1.0f;
    air_mass_factor = pavi_clamp(in->map_kpa / 100.0f, 0.15f, 2.5f);
    displacement_factor = c->engine_displacement_l / 2.0f;
    injector_factor = 440.0f / pavi_max(50.0f, c->injector_flow_cc_min);
    out->injector_pulse_ms = pavi_clamp(1.15f + (ve / 100.0f) * 6.8f * air_mass_factor
                                                * displacement_factor * injector_factor
                                                * warmup * accel,
                                       0.0f,
                                       30.0f);
    cycle_ms = in->rpm > 1.0f ? 120000.0f / in->rpm : 100000.0f;
    out->injector_duty_pct = pavi_clamp((out->injector_pulse_ms / cycle_ms) * 100.0f, 0.0f, 100.0f);
    out->dwell_ms = pavi_clamp(3.2f + (13.8f - in->battery_v) * 0.18f, 2.0f, 5.0f);
    out->idle_command_pct = pavi_clamp(35.0f + (900.0f - in->rpm) * 0.045f
                                               + pavi_max(0.0f, 70.0f - in->coolant_c) * 0.18f,
                                      0.0f,
                                      100.0f);
    out->boost_pwm_pct = in->map_kpa > 105.0f
                             ? pavi_clamp(20.0f + in->tps_pct * 0.45f, 0.0f, 80.0f)
                             : 0.0f;

    cut = out->cut_reason != PAVI_ECU_CUT_NONE;
    out->injectors_enabled = !cut && (in->cranking || in->rpm > 250.0f);
    out->ignition_enabled = !cut && (in->cranking || in->rpm > 250.0f);
    out->warning = cut || in->coolant_c > 108.0f || out->injector_duty_pct > 90.0f;
    if (cut) {
        out->injector_pulse_ms = 0.0f;
        out->injector_duty_pct = 0.0f;
        out->boost_pwm_pct = 0.0f;
    }
    if (!pavi_finite_outputs(out)) {
        *runtime = runtime_before;
        pavi_fail_outputs(out, PAVI_ECU_CUT_INVALID_OUTPUT);
    }
}

const char* pavi_ecu_cut_reason_text(PaviEcuCutReason reason) {
    switch (reason) {
        case PAVI_ECU_CUT_NONE: return "NONE";
        case PAVI_ECU_CUT_IGNITION_OFF: return "IGNITION_OFF";
        case PAVI_ECU_CUT_REV_LIMIT: return "REV_LIMIT";
        case PAVI_ECU_CUT_LAUNCH_LIMIT: return "LAUNCH_LIMIT";
        case PAVI_ECU_CUT_OVERBOOST: return "OVERBOOST";
        case PAVI_ECU_CUT_SENSOR_FAULT: return "SENSOR_FAULT";
        case PAVI_ECU_CUT_LOW_BATTERY: return "LOW_BATTERY";
        case PAVI_ECU_CUT_INVALID_INPUT: return "INVALID_INPUT";
        case PAVI_ECU_CUT_INVALID_DT: return "INVALID_DT";
        case PAVI_ECU_CUT_INVALID_CALIBRATION: return "INVALID_CALIBRATION";
        case PAVI_ECU_CUT_INVALID_STATE: return "INVALID_STATE";
        case PAVI_ECU_CUT_INVALID_OUTPUT: return "INVALID_OUTPUT";
        default: return "UNKNOWN";
    }
}
