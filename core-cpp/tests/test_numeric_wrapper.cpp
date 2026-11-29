#include "pavi_ecu_core.hpp"
#include "pavi_ecu_shared_core.h"
#include <cassert>
#include <cmath>
#include <limits>
#include <string>
#include <iostream>
using namespace pavi::ecu;
static bool near(float a,float b){return std::fabs(a-b)<=1e-5F;}
static void compare(const ControlOutputs& a,const PaviEcuOutputs& b){
    assert(near(a.injector_pulse_ms,b.injector_pulse_ms)); assert(near(a.injector_duty_pct,b.injector_duty_pct));
    assert(near(a.ignition_advance_deg,b.ignition_advance_deg)); assert(near(a.dwell_ms,b.dwell_ms));
    assert(near(a.idle_command_pct,b.idle_command_pct)); assert(near(a.boost_pwm_pct,b.boost_pwm_pct));
    assert(near(a.calculated_load_pct,b.calculated_load_pct)); assert(a.fuel_pump==(b.fuel_pump!=0));
    assert(a.fan==(b.fan!=0)); assert(a.injectors_enabled==(b.injectors_enabled!=0));
    assert(a.ignition_enabled==(b.ignition_enabled!=0)); assert(a.launch_active==(b.launch_active!=0));
    assert(a.warning==(b.warning!=0)); assert(static_cast<unsigned>(a.cut_reason)==static_cast<unsigned>(b.cut_reason));
}
int main(){
    auto cal=make_default_calibration(); PaviEcuCalibration c{}; pavi_ecu_default_calibration(&c);
    const float nan=std::numeric_limits<float>::quiet_NaN(); const float inf=std::numeric_limits<float>::infinity();
    for (int mode=0;mode<5;mode++){
        RuntimeState cppState{}; PaviEcuRuntime cState{}; pavi_ecu_reset_runtime(&cState);
        cppState.fan_latched=true; cppState.fuel_pump_prime=true; cppState.ignition_on_seconds=.5F; cppState.loop_counter=9;
        cState.fan_latched=1; cState.fuel_pump_prime=1; cState.ignition_on_seconds=.5F; cState.loop_counter=9;
        SensorInputs x; x.ignition_on=true; x.cranking=true; x.rpm=3000; x.map_kpa=100; x.tps_pct=25; x.coolant_c=90; x.iat_c=30; x.battery_v=13.8F; x.lambda=1;
        PaviEcuInputs in{}; in.ignition_on=1; in.cranking=1; in.rpm=3000; in.map_kpa=100; in.tps_pct=25; in.coolant_c=90; in.iat_c=30; in.battery_v=13.8F; in.lambda_value=1;
        float dt=.01F;
        if(mode==0){dt=nan;}
        if(mode==1){x.tps_pct=nan; in.tps_pct=nan;}
        if(mode==2){x.map_kpa=inf; in.map_kpa=inf;}
        if(mode==3){x.lambda=0; in.lambda_value=0;}
        if(mode==4){dt=.25F;}
        const auto a=step(cal,cppState,x,dt); PaviEcuOutputs b{}; pavi_ecu_step(&c,&cState,&in,dt,&b); compare(a,b);
        assert(cppState.fan_latched==(cState.fan_latched!=0)); assert(cppState.fuel_pump_prime==(cState.fuel_pump_prime!=0));
        assert(near(cppState.ignition_on_seconds,cState.ignition_on_seconds)); assert(cppState.loop_counter==cState.loop_counter);
        if(mode<4){assert(static_cast<unsigned>(a.cut_reason)==(mode==0?8U:7U)); assert(a.warning); assert(!a.fuel_pump&&!a.fan&&!a.injectors_enabled&&!a.ignition_enabled); assert(cppState.loop_counter==9);}
        else {assert(a.cut_reason==CutReason::None); assert(a.injectors_enabled); assert(cppState.loop_counter==10);}
    }
    assert(std::string(cut_reason_text(CutReason::InvalidDt))=="INVALID_DT");
    std::cout<<"NUMERIC_WRAPPER_PARITY=PASS cases=5 fields=14 recovery-state=PASS\n";
}
