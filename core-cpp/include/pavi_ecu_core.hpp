#pragma once

#include <array>
#include <cstdint>

namespace pavi::ecu {

constexpr std::size_t kRpmBins = 8;
constexpr std::size_t kLoadBins = 8;

struct SensorInputs {
    float rpm = 0.0F;
    float map_kpa = 100.0F;
    float tps_pct = 0.0F;
    float coolant_c = 25.0F;
    float iat_c = 25.0F;
    float battery_v = 12.6F;
    float lambda = 1.0F;
    float vehicle_kph = 0.0F;
    std::uint8_t gear = 0;
    bool ignition_on = false;
    bool cranking = false;
    bool clutch = false;
    bool launch_request = false;
    bool sensor_fault = false;
};

struct Calibration {
    std::array<float, kRpmBins> rpm_axis{800, 1500, 2500, 3500, 4500, 5500, 6500, 7500};
    std::array<float, kLoadBins> load_axis{30, 50, 70, 90, 110, 140, 180, 220};
    std::array<std::array<float, kLoadBins>, kRpmBins> ve_table{};
    std::array<std::array<float, kLoadBins>, kRpmBins> ignition_table{};

    float injector_flow_cc_min = 440.0F;
    float engine_displacement_l = 2.0F;
    std::uint8_t cylinders = 4;
    float stoich_afr = 14.7F;
    float rev_limit_rpm = 7200.0F;
    float launch_limit_rpm = 4000.0F;
    float overboost_kpa = 220.0F;
    float fan_on_c = 95.0F;
    float fan_off_c = 90.0F;
    float min_battery_v = 10.0F;
};

struct RuntimeState {
    bool fan_latched = false;
    bool fuel_pump_prime = false;
    float ignition_on_seconds = 0.0F;
    std::uint64_t loop_counter = 0;
};

enum class CutReason : std::uint8_t {
    None,
    IgnitionOff,
    RevLimit,
    LaunchLimit,
    Overboost,
    SensorFault,
    LowBattery = 6,
    InvalidInput = 7,
    InvalidDt = 8,
    InvalidCalibration = 9,
    InvalidState = 10,
    InvalidOutput = 11
};

struct ControlOutputs {
    float injector_pulse_ms = 0.0F;
    float injector_duty_pct = 0.0F;
    float ignition_advance_deg = 0.0F;
    float dwell_ms = 0.0F;
    float idle_command_pct = 0.0F;
    float boost_pwm_pct = 0.0F;
    float calculated_load_pct = 0.0F;
    bool fuel_pump = false;
    bool fan = false;
    bool injectors_enabled = false;
    bool ignition_enabled = false;
    bool launch_active = false;
    bool warning = false;
    CutReason cut_reason = CutReason::None;
};

Calibration make_default_calibration();
ControlOutputs step(const Calibration& calibration,
                    RuntimeState& runtime,
                    const SensorInputs& inputs,
                    float dt_seconds);
const char* cut_reason_text(CutReason reason);

}  // namespace pavi::ecu
