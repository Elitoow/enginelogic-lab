#include "pavi_ecu_core.hpp"

#include <cassert>
#include <iostream>

using namespace pavi::ecu;

int main() {
    auto calibration = make_default_calibration();
    RuntimeState runtime;
    SensorInputs in;

    auto out = step(calibration, runtime, in, 0.01F);
    assert(out.cut_reason == CutReason::IgnitionOff);
    assert(!out.fuel_pump);

    in.ignition_on = true;
    out = step(calibration, runtime, in, 0.01F);
    assert(out.fuel_pump);

    in.cranking = true;
    in.rpm = 280.0F;
    out = step(calibration, runtime, in, 0.01F);
    assert(out.injectors_enabled);
    assert(out.ignition_enabled);

    in.cranking = false;
    in.rpm = 3000.0F;
    in.map_kpa = 150.0F;
    in.tps_pct = 75.0F;
    in.coolant_c = 90.0F;
    in.battery_v = 13.8F;
    out = step(calibration, runtime, in, 0.01F);
    assert(out.cut_reason == CutReason::None);
    assert(out.injector_pulse_ms > 1.0F);
    assert(out.ignition_advance_deg > 0.0F);

    in.map_kpa = 230.0F;
    out = step(calibration, runtime, in, 0.01F);
    assert(out.cut_reason == CutReason::Overboost);
    assert(!out.injectors_enabled);

    in.map_kpa = 100.0F;
    in.rpm = 4050.0F;
    in.launch_request = true;
    in.clutch = true;
    in.vehicle_kph = 0.0F;
    out = step(calibration, runtime, in, 0.01F);
    assert(out.cut_reason == CutReason::LaunchLimit);

    std::cout << "PAVI ECU core tests: PASS\n";
    std::cout << "loops=" << runtime.loop_counter << "\n";
    return 0;
}
