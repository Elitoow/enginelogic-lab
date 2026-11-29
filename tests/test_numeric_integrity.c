#define _CRT_SECURE_NO_WARNINGS
#include "pavi_ecu_shared_core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXPECT_INVALID_INPUT 7
#define EXPECT_INVALID_DT 8
#define EXPECT_INVALID_CALIBRATION 9
#define EXPECT_INVALID_STATE 10
#define EXPECT_INVALID_OUTPUT 11

static int split(char* line, char* fields[], int cap) {
    int count = 0;
    char* cursor = line;
    while (*cursor != '\0' && count < cap) {
        char* comma;
        char* end;
        fields[count++] = cursor;
        comma = strchr(cursor, ',');
        if (comma) {
            *comma = '\0';
            cursor = comma + 1;
        } else {
            end = cursor + strlen(cursor);
            while (end > cursor && (end[-1] == '\r' || end[-1] == '\n')) *--end = '\0';
            break;
        }
    }
    return count;
}
static float number(const char* text) { return strtof(text, NULL); }
static int integer(const char* text) { return (int)strtol(text, NULL, 10); }
static int is_finite_outputs(const PaviEcuOutputs* o) {
    return isfinite(o->injector_pulse_ms) && isfinite(o->injector_duty_pct) &&
           isfinite(o->ignition_advance_deg) && isfinite(o->dwell_ms) &&
           isfinite(o->idle_command_pct) && isfinite(o->boost_pwm_pct) &&
           isfinite(o->calculated_load_pct);
}
static int is_safe_zero(const PaviEcuOutputs* o) {
    return o->injector_pulse_ms == 0.0f && o->injector_duty_pct == 0.0f &&
           o->ignition_advance_deg == 0.0f && o->dwell_ms == 0.0f &&
           o->idle_command_pct == 0.0f && o->boost_pwm_pct == 0.0f &&
           o->calculated_load_pct == 0.0f && !o->fuel_pump && !o->fan &&
           !o->injectors_enabled && !o->ignition_enabled && !o->launch_active && o->warning;
}
static int invalid_expected(const char* name) {
    if (strncmp(name, "dt_", 3) == 0 && strcmp(name, "dt_zero") != 0 && strcmp(name, "dt_max") != 0) return EXPECT_INVALID_DT;
    if (strcmp(name, "sensor_fault") == 0) return 5;
    if (strcmp(name, "bounds_low") == 0) return 1;
    if (strcmp(name, "bounds_high") == 0) return 4;
    if (strcmp(name, "valid") == 0 || strcmp(name, "valid_recovery") == 0 || strcmp(name, "dt_zero") == 0 || strcmp(name, "dt_max") == 0) return 0;
    return EXPECT_INVALID_INPUT;
}
static int reject_calibration(PaviEcuCalibration* c) {
    PaviEcuInputs in = {0}; PaviEcuRuntime state = {1,1,0.5f,9}; PaviEcuRuntime before=state; PaviEcuOutputs out={0};
    in.rpm=3000; in.map_kpa=100; in.tps_pct=25; in.coolant_c=90; in.iat_c=30; in.battery_v=13.8f; in.lambda_value=1; in.ignition_on=1; in.cranking=1;
    pavi_ecu_step(c,&state,&in,0.01f,&out);
    return out.cut_reason == EXPECT_INVALID_CALIBRATION &&
           state.fan_latched == before.fan_latched && state.fuel_pump_prime == before.fuel_pump_prime &&
           state.ignition_on_seconds == before.ignition_on_seconds && state.loop_counter == before.loop_counter && is_safe_zero(&out);
}
int main(int argc, char** argv) {
    FILE* file;
    char line[512];
    unsigned int line_no = 0;
    if (argc != 2) return 90;
    file = fopen(argv[1], "rb");
    if (!file) return 91;

    while (fgets(line, sizeof(line), file)) {
        if (line[0] == 10 || line[0] == 13) continue;
        char* f[16]; int n; int expected; PaviEcuInputs in = {0}; PaviEcuCalibration cal;
        PaviEcuRuntime state = {0}; PaviEcuRuntime before; PaviEcuOutputs out = {0};
        if (line_no++ == 0) continue;
        n = split(line, f, 16); if (n != 16) return 92;
        expected = invalid_expected(f[0]);
        in.rpm=number(f[2]); in.map_kpa=number(f[3]); in.tps_pct=number(f[4]); in.coolant_c=number(f[5]);
        in.iat_c=number(f[6]); in.battery_v=number(f[7]); in.lambda_value=number(f[8]); in.vehicle_kph=number(f[9]);
        in.gear=(uint8_t)integer(f[10]); in.ignition_on=(uint8_t)integer(f[11]); in.cranking=(uint8_t)integer(f[12]);
        in.clutch=(uint8_t)integer(f[13]); in.launch_request=(uint8_t)integer(f[14]); in.sensor_fault=(uint8_t)integer(f[15]);
        pavi_ecu_default_calibration(&cal); before=state;
        pavi_ecu_step(&cal, &state, &in, number(f[1]), &out);
        if (out.cut_reason != (PaviEcuCutReason)expected) { fprintf(stderr, "%s: expected diagnostic %d got %d\n", f[0], expected, (int)out.cut_reason); return 1; }
        if (!is_finite_outputs(&out)) { fprintf(stderr, "%s: non-finite output\n", f[0]); return 2; }
        if (expected == EXPECT_INVALID_INPUT || expected == EXPECT_INVALID_DT) {
            if (state.fan_latched != before.fan_latched || state.fuel_pump_prime != before.fuel_pump_prime || state.ignition_on_seconds != before.ignition_on_seconds || state.loop_counter != before.loop_counter) { fprintf(stderr, "%s: invalid input changed runtime\n", f[0]); return 3; }
            if (!is_safe_zero(&out)) { fprintf(stderr, "%s: invalid input did not produce fail-safe output\n", f[0]); return 4; }
        }
        if ((strcmp(f[0], "valid_recovery") == 0) && (out.warning || !out.injectors_enabled || state.loop_counter != 1)) { fprintf(stderr, "valid recovery failed\n"); return 5; }
        printf("%s,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%u,%u,%u,%u,%u,%u,%u,%u,%.9g,%llu\n", f[0], (int)out.cut_reason,
               out.injector_pulse_ms, out.injector_duty_pct, out.ignition_advance_deg, out.dwell_ms,
               out.idle_command_pct, out.boost_pwm_pct, out.calculated_load_pct,
               out.fuel_pump, out.fan, out.injectors_enabled, out.ignition_enabled, out.launch_active, out.warning,
               state.fan_latched, state.fuel_pump_prime, state.ignition_on_seconds,
               (unsigned long long)state.loop_counter);
    }
    fclose(file);
    {
        PaviEcuCalibration cal; PaviEcuInputs in = {0}; PaviEcuRuntime state = {1, 1, 0.5f, 9};
        PaviEcuRuntime before; PaviEcuOutputs out = {0};
        pavi_ecu_default_calibration(&cal); in.ignition_on=1; in.cranking=1; in.rpm=3000; in.map_kpa=100; in.tps_pct=25; in.coolant_c=90; in.iat_c=30; in.battery_v=13.8f; in.lambda_value=1;
        before=state; cal.ve_table[2][2]=NAN; pavi_ecu_step(&cal,&state,&in,0.01f,&out);
        if (out.cut_reason != EXPECT_INVALID_CALIBRATION || state.ignition_on_seconds != before.ignition_on_seconds || !is_safe_zero(&out)) return 6;
        pavi_ecu_default_calibration(&cal); state.ignition_on_seconds=NAN; before=state;
        pavi_ecu_step(&cal,&state,&in,0.01f,&out);
        if (out.cut_reason != EXPECT_INVALID_STATE || !isnan(state.ignition_on_seconds) || !is_safe_zero(&out)) return 7;
        pavi_ecu_reset_runtime(&state); state.fan_latched=1; state.fuel_pump_prime=1; state.ignition_on_seconds=0.5f; state.loop_counter=9; before=state;
        pavi_ecu_step(&cal,&state,&in,NAN,&out);
        if (out.cut_reason != EXPECT_INVALID_DT || state.ignition_on_seconds != before.ignition_on_seconds || state.loop_counter != before.loop_counter || !is_safe_zero(&out)) return 8;
        pavi_ecu_step(&cal,&state,&in,0.01f,&out);
        if (out.cut_reason != 0 || out.warning || !out.injectors_enabled || fabsf(state.ignition_on_seconds-0.51f)>0.000001f) return 9;
        pavi_ecu_reset_runtime(&state); state.ignition_on_seconds=0.5f; state.loop_counter=9; in.tps_pct=NAN; before=state;
        pavi_ecu_step(&cal,&state,&in,0.01f,&out);
        if (out.cut_reason != EXPECT_INVALID_INPUT || state.ignition_on_seconds != before.ignition_on_seconds || state.loop_counter != before.loop_counter) return 33;
        in.tps_pct=25; pavi_ecu_step(&cal,&state,&in,0.01f,&out);
        if (out.cut_reason != 0 || out.warning || !out.injectors_enabled || fabsf(state.ignition_on_seconds-0.51f)>0.000001f) return 34;
    }
    {
        PaviEcuCalibration cal; float* fields[153]; unsigned int count=0, r, l, i; float saved;
        pavi_ecu_default_calibration(&cal);
        for (i=0;i<PAVI_ECU_RPM_BINS;i++) fields[count++]=&cal.rpm_axis[i];
        for (i=0;i<PAVI_ECU_LOAD_BINS;i++) fields[count++]=&cal.load_axis[i];
        for (r=0;r<PAVI_ECU_RPM_BINS;r++) for (l=0;l<PAVI_ECU_LOAD_BINS;l++) fields[count++]=&cal.ve_table[r][l];
        for (r=0;r<PAVI_ECU_RPM_BINS;r++) for (l=0;l<PAVI_ECU_LOAD_BINS;l++) fields[count++]=&cal.ignition_table[r][l];
        fields[count++]=&cal.injector_flow_cc_min; fields[count++]=&cal.engine_displacement_l; fields[count++]=&cal.stoich_afr;
        fields[count++]=&cal.rev_limit_rpm; fields[count++]=&cal.launch_limit_rpm; fields[count++]=&cal.overboost_kpa;
        fields[count++]=&cal.fan_on_c; fields[count++]=&cal.fan_off_c; fields[count++]=&cal.min_battery_v;
        if (count != 153U) return 10;
        for (i=0;i<count;i++) {
            saved=*fields[i]; *fields[i]=NAN; if (!reject_calibration(&cal)) return 11;
            *fields[i]=INFINITY; if (!reject_calibration(&cal)) return 12;
            *fields[i]=-INFINITY; if (!reject_calibration(&cal)) return 13;
            *fields[i]=saved;
        }
        pavi_ecu_default_calibration(&cal); cal.rpm_axis[1]=cal.rpm_axis[0]; if (!reject_calibration(&cal)) return 14;
        pavi_ecu_default_calibration(&cal); cal.load_axis[2]=cal.load_axis[1]; if (!reject_calibration(&cal)) return 15;
        pavi_ecu_default_calibration(&cal); cal.ve_table[0][0]=200.1f; if (!reject_calibration(&cal)) return 16;
        pavi_ecu_default_calibration(&cal); cal.ignition_table[0][0]=-30.1f; if (!reject_calibration(&cal)) return 17;
        pavi_ecu_default_calibration(&cal); cal.injector_flow_cc_min=49; if (!reject_calibration(&cal)) return 18;
        pavi_ecu_default_calibration(&cal); cal.engine_displacement_l=20.1f; if (!reject_calibration(&cal)) return 19;
        pavi_ecu_default_calibration(&cal); cal.cylinders=0; if (!reject_calibration(&cal)) return 20;
        pavi_ecu_default_calibration(&cal); cal.cylinders=17; if (!reject_calibration(&cal)) return 21;
        pavi_ecu_default_calibration(&cal); cal.stoich_afr=4.9f; if (!reject_calibration(&cal)) return 22;
        pavi_ecu_default_calibration(&cal); cal.rev_limit_rpm=0; if (!reject_calibration(&cal)) return 23;
        pavi_ecu_default_calibration(&cal); cal.launch_limit_rpm=7201; if (!reject_calibration(&cal)) return 24;
        pavi_ecu_default_calibration(&cal); cal.overboost_kpa=501; if (!reject_calibration(&cal)) return 25;
        pavi_ecu_default_calibration(&cal); cal.fan_on_c=151; if (!reject_calibration(&cal)) return 26;
        pavi_ecu_default_calibration(&cal); cal.fan_off_c=96; if (!reject_calibration(&cal)) return 27;
        pavi_ecu_default_calibration(&cal); cal.min_battery_v=24.1f; if (!reject_calibration(&cal)) return 28;
        printf("CALIBRATION_AUDIT=PASS fields=%u nonfinite=NaN,+Inf,-Inf ranges=PASS\n",count);
    }
    {
        PaviEcuCalibration cal; PaviEcuInputs in={0}; PaviEcuRuntime state; PaviEcuOutputs out={0};
        pavi_ecu_default_calibration(&cal); in.ignition_on=1; in.rpm=3000; in.map_kpa=100; in.tps_pct=25; in.coolant_c=90; in.iat_c=30; in.battery_v=13.8f; in.lambda_value=1; in.cranking=1;
        pavi_ecu_reset_runtime(&state); state.ignition_on_seconds=NAN; pavi_ecu_step(&cal,&state,&in,0.01f,&out); if (out.cut_reason != EXPECT_INVALID_STATE || !isnan(state.ignition_on_seconds) || !is_safe_zero(&out)) return 29;
        pavi_ecu_reset_runtime(&state); state.ignition_on_seconds=INFINITY; pavi_ecu_step(&cal,&state,&in,0.01f,&out); if (out.cut_reason != EXPECT_INVALID_STATE || !isinf(state.ignition_on_seconds)) return 30;
        pavi_ecu_reset_runtime(&state); state.ignition_on_seconds=-1; pavi_ecu_step(&cal,&state,&in,0.01f,&out); if (out.cut_reason != EXPECT_INVALID_STATE) return 31;
        pavi_ecu_reset_runtime(&state); state.fan_latched=2; pavi_ecu_step(&cal,&state,&in,0.01f,&out); if (out.cut_reason != EXPECT_INVALID_STATE || state.fan_latched != 2) return 32;
        printf("RUNTIME_AUDIT=PASS invalid_state=unchanged\n");
    }
    printf("NUMERIC_INTEGRITY_NATIVE=PASS vectors=%u\n", line_no-1U);
    return 0;
}
