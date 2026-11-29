#ifndef PAVI_ECU_SHARED_CORE_H
#define PAVI_ECU_SHARED_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PAVI_ECU_RPM_BINS 8
#define PAVI_ECU_LOAD_BINS 8
#define PAVI_ECU_MAX_DT_SECONDS 0.25f

typedef enum PaviEcuCutReason {
    PAVI_ECU_CUT_NONE = 0,
    PAVI_ECU_CUT_IGNITION_OFF = 1,
    PAVI_ECU_CUT_REV_LIMIT = 2,
    PAVI_ECU_CUT_LAUNCH_LIMIT = 3,
    PAVI_ECU_CUT_OVERBOOST = 4,
    PAVI_ECU_CUT_SENSOR_FAULT = 5,
    PAVI_ECU_CUT_LOW_BATTERY = 6,
    PAVI_ECU_CUT_INVALID_INPUT = 7,
    PAVI_ECU_CUT_INVALID_DT = 8,
    PAVI_ECU_CUT_INVALID_CALIBRATION = 9,
    PAVI_ECU_CUT_INVALID_STATE = 10,
    PAVI_ECU_CUT_INVALID_OUTPUT = 11
} PaviEcuCutReason;

typedef struct PaviEcuInputs {
    float rpm;
    float map_kpa;
    float tps_pct;
    float coolant_c;
    float iat_c;
    float battery_v;
    float lambda_value;
    float vehicle_kph;
    uint8_t gear;
    uint8_t ignition_on;
    uint8_t cranking;
    uint8_t clutch;
    uint8_t launch_request;
    uint8_t sensor_fault;
} PaviEcuInputs;

typedef struct PaviEcuCalibration {
    float rpm_axis[PAVI_ECU_RPM_BINS];
    float load_axis[PAVI_ECU_LOAD_BINS];
    float ve_table[PAVI_ECU_RPM_BINS][PAVI_ECU_LOAD_BINS];
    float ignition_table[PAVI_ECU_RPM_BINS][PAVI_ECU_LOAD_BINS];
    float injector_flow_cc_min;
    float engine_displacement_l;
    uint8_t cylinders;
    float stoich_afr;
    float rev_limit_rpm;
    float launch_limit_rpm;
    float overboost_kpa;
    float fan_on_c;
    float fan_off_c;
    float min_battery_v;
} PaviEcuCalibration;

typedef struct PaviEcuRuntime {
    uint8_t fan_latched;
    uint8_t fuel_pump_prime;
    float ignition_on_seconds;
    uint64_t loop_counter;
} PaviEcuRuntime;

typedef struct PaviEcuOutputs {
    float injector_pulse_ms;
    float injector_duty_pct;
    float ignition_advance_deg;
    float dwell_ms;
    float idle_command_pct;
    float boost_pwm_pct;
    float calculated_load_pct;
    uint8_t fuel_pump;
    uint8_t fan;
    uint8_t injectors_enabled;
    uint8_t ignition_enabled;
    uint8_t launch_active;
    uint8_t warning;
    PaviEcuCutReason cut_reason;
} PaviEcuOutputs;

void pavi_ecu_default_calibration(PaviEcuCalibration* calibration);
void pavi_ecu_reset_runtime(PaviEcuRuntime* runtime);
void pavi_ecu_step(const PaviEcuCalibration* calibration,
                   PaviEcuRuntime* runtime,
                   const PaviEcuInputs* inputs,
                   float dt_seconds,
                   PaviEcuOutputs* outputs);
const char* pavi_ecu_cut_reason_text(PaviEcuCutReason reason);

#ifdef __cplusplus
}
#endif

#endif
