#include "pavi_ecu_shared_core.h"

#if defined(__wasm__)
#define PAVI_EXPORT(name) __attribute__((export_name(name)))
#else
#define PAVI_EXPORT(name)
#endif

static PaviEcuCalibration g_calibration;
static PaviEcuRuntime g_runtime;
static PaviEcuOutputs g_outputs;

PAVI_EXPORT("pavi_experience_reset")
void pavi_experience_reset(void) {
    pavi_ecu_default_calibration(&g_calibration);
    pavi_ecu_reset_runtime(&g_runtime);
    g_outputs.injector_pulse_ms = 0.0f;
    g_outputs.injector_duty_pct = 0.0f;
    g_outputs.ignition_advance_deg = 0.0f;
    g_outputs.dwell_ms = 0.0f;
    g_outputs.idle_command_pct = 0.0f;
    g_outputs.boost_pwm_pct = 0.0f;
    g_outputs.calculated_load_pct = 0.0f;
    g_outputs.fuel_pump = 0;
    g_outputs.fan = 0;
    g_outputs.injectors_enabled = 0;
    g_outputs.ignition_enabled = 0;
    g_outputs.launch_active = 0;
    g_outputs.warning = 0;
    g_outputs.cut_reason = PAVI_ECU_CUT_IGNITION_OFF;
}

PAVI_EXPORT("pavi_experience_step")
void pavi_experience_step(float dt_seconds,
                          float rpm,
                          float map_kpa,
                          float tps_pct,
                          float coolant_c,
                          float iat_c,
                          float battery_v,
                          float lambda_value,
                          float vehicle_kph,
                          int gear,
                          int ignition_on,
                          int cranking,
                          int clutch,
                          int launch_request,
                          int sensor_fault) {
    PaviEcuInputs inputs;
    inputs.rpm = rpm;
    inputs.map_kpa = map_kpa;
    inputs.tps_pct = tps_pct;
    inputs.coolant_c = coolant_c;
    inputs.iat_c = iat_c;
    inputs.battery_v = battery_v;
    inputs.lambda_value = lambda_value;
    inputs.vehicle_kph = vehicle_kph;
    inputs.gear = (gear >= 0 && gear <= 6) ? (uint8_t)gear : 7U;
    inputs.ignition_on = (ignition_on == 0 || ignition_on == 1) ? (uint8_t)ignition_on : 2U;
    inputs.cranking = (cranking == 0 || cranking == 1) ? (uint8_t)cranking : 2U;
    inputs.clutch = (clutch == 0 || clutch == 1) ? (uint8_t)clutch : 2U;
    inputs.launch_request = (launch_request == 0 || launch_request == 1) ? (uint8_t)launch_request : 2U;
    inputs.sensor_fault = (sensor_fault == 0 || sensor_fault == 1) ? (uint8_t)sensor_fault : 2U;
    pavi_ecu_step(&g_calibration, &g_runtime, &inputs, dt_seconds, &g_outputs);
}

#define FLOAT_GETTER(fn_name, field_name) \
    PAVI_EXPORT(#fn_name) float fn_name(void) { return g_outputs.field_name; }
#define INT_GETTER(fn_name, field_name) \
    PAVI_EXPORT(#fn_name) int fn_name(void) { return (int)g_outputs.field_name; }

FLOAT_GETTER(pavi_get_pulse_ms, injector_pulse_ms)
FLOAT_GETTER(pavi_get_duty_pct, injector_duty_pct)
FLOAT_GETTER(pavi_get_advance_deg, ignition_advance_deg)
FLOAT_GETTER(pavi_get_dwell_ms, dwell_ms)
FLOAT_GETTER(pavi_get_idle_pct, idle_command_pct)
FLOAT_GETTER(pavi_get_boost_pwm_pct, boost_pwm_pct)
FLOAT_GETTER(pavi_get_calculated_load_pct, calculated_load_pct)
INT_GETTER(pavi_get_fuel_pump, fuel_pump)
INT_GETTER(pavi_get_fan, fan)
INT_GETTER(pavi_get_injectors_enabled, injectors_enabled)
INT_GETTER(pavi_get_ignition_enabled, ignition_enabled)
INT_GETTER(pavi_get_launch_active, launch_active)
INT_GETTER(pavi_get_warning, warning)
INT_GETTER(pavi_get_cut_reason, cut_reason)

PAVI_EXPORT("pavi_get_loop_counter_low")
int pavi_get_loop_counter_low(void) {
    return (int)(g_runtime.loop_counter & 0x7fffffffU);
}

PAVI_EXPORT("pavi_get_fan_latched")
int pavi_get_fan_latched(void) { return (int)g_runtime.fan_latched; }
PAVI_EXPORT("pavi_get_fuel_pump_prime")
int pavi_get_fuel_pump_prime(void) { return (int)g_runtime.fuel_pump_prime; }
PAVI_EXPORT("pavi_get_ignition_on_seconds")
float pavi_get_ignition_on_seconds(void) { return g_runtime.ignition_on_seconds; }
