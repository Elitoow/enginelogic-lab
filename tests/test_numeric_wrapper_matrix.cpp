#include "pavi_ecu_core.hpp"
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace pavi::ecu;
static std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out; std::stringstream ss(s); std::string field;
    while (std::getline(ss, field, ',')) out.push_back(field);
    if (!out.empty() && !out.back().empty() && out.back().back()=='\r') out.back().pop_back();
    return out;
}
static float f(const std::string& s) { return std::strtof(s.c_str(), nullptr); }
static int i(const std::string& s) { return std::stoi(s); }
static int expected(const std::string& n) {
    if(n.rfind("dt_",0)==0 && n!="dt_zero" && n!="dt_max") return 8;
    if(n=="sensor_fault") return 5;
    if(n=="bounds_low") return 1;
    if(n=="bounds_high") return 4;
    if(n=="valid"||n=="valid_recovery"||n=="dt_zero"||n=="dt_max") return 0;
    return 7;
}
static bool safe(const ControlOutputs& o) {
    return o.injector_pulse_ms==0 && o.injector_duty_pct==0 && o.ignition_advance_deg==0 && o.dwell_ms==0 &&
      o.idle_command_pct==0 && o.boost_pwm_pct==0 && o.calculated_load_pct==0 && !o.fuel_pump && !o.fan &&
      !o.injectors_enabled && !o.ignition_enabled && !o.launch_active && o.warning;
}
static bool sameState(const RuntimeState& a,const RuntimeState& b) {
    return a.fan_latched==b.fan_latched && a.fuel_pump_prime==b.fuel_pump_prime &&
      a.ignition_on_seconds==b.ignition_on_seconds && a.loop_counter==b.loop_counter;
}
static void emit(const std::string& name,const ControlOutputs& o,const RuntimeState& s) {
    std::cout<<std::setprecision(9)<<name<<','<<static_cast<int>(o.cut_reason)<<','<<o.injector_pulse_ms<<','<<o.injector_duty_pct<<','
      <<o.ignition_advance_deg<<','<<o.dwell_ms<<','<<o.idle_command_pct<<','<<o.boost_pwm_pct<<','<<o.calculated_load_pct<<','
      <<o.fuel_pump<<','<<o.fan<<','<<o.injectors_enabled<<','<<o.ignition_enabled<<','<<o.launch_active<<','<<o.warning<<','
      <<s.fan_latched<<','<<s.fuel_pump_prime<<','<<s.ignition_on_seconds<<','<<s.loop_counter<<'\n';
}
int main(int argc,char** argv) {
    if(argc!=2) return 90;
    std::ifstream file(argv[1]); if(!file) return 91;
    std::string line; if(!std::getline(file,line)) return 92;
    std::vector<std::string> validFields; unsigned total=0,skipped=0;
    while(std::getline(file,line)) {
        if (line.empty()) {
            continue;
        }
        auto v = split(line);
        if (v.size() != 16) {
            return 93;
        }
        ++total;
        const bool rawBoolInvalid=(i(v[11])!=0&&i(v[11])!=1)||(i(v[12])!=0&&i(v[12])!=1)||
          (i(v[13])!=0&&i(v[13])!=1)||(i(v[14])!=0&&i(v[14])!=1)||(i(v[15])!=0&&i(v[15])!=1);
        if(rawBoolInvalid){std::cout<<"SKIP_INVALID_BOOL,"<<v[0]<<'\n';++skipped;continue;}
        Calibration cal=make_default_calibration(); RuntimeState runtime{}; SensorInputs in{};
        in.rpm=f(v[2]); in.map_kpa=f(v[3]); in.tps_pct=f(v[4]); in.coolant_c=f(v[5]); in.iat_c=f(v[6]);
        in.battery_v=f(v[7]); in.lambda=f(v[8]); in.vehicle_kph=f(v[9]); in.gear=static_cast<std::uint8_t>(i(v[10]));
        in.ignition_on=i(v[11])!=0; in.cranking=i(v[12])!=0; in.clutch=i(v[13])!=0; in.launch_request=i(v[14])!=0; in.sensor_fault=i(v[15])!=0;
        const auto out=step(cal,runtime,in,f(v[1]));
        if(static_cast<int>(out.cut_reason)!=expected(v[0])){std::cerr<<v[0]<<": diagnostic mismatch\n";return 1;}
        const float vals[]={out.injector_pulse_ms,out.injector_duty_pct,out.ignition_advance_deg,out.dwell_ms,out.idle_command_pct,out.boost_pwm_pct,out.calculated_load_pct};
        for(float x:vals) if(!std::isfinite(x)){std::cerr<<v[0]<<": nonfinite output\n";return 2;}
        if(expected(v[0])==7||expected(v[0])==8){if(!safe(out)||runtime.loop_counter!=0||runtime.ignition_on_seconds!=0){std::cerr<<v[0]<<": fail-safe mismatch\n";return 3;}}
        if(v[0]=="valid") { validFields=v; }
        emit(v[0],out,runtime);
    }
    if(total!=60||skipped!=5||validFields.size()!=16) {std::cerr<<"matrix coverage mismatch total="<<total<<" skipped="<<skipped<<'\n';return 4;}
    // Consecutive invalid floats do not change state, then a valid call advances once.
    Calibration cal=make_default_calibration(); RuntimeState state{}; SensorInputs in{};
    in.ignition_on=true; in.cranking=true; in.rpm=3000; in.map_kpa=100; in.tps_pct=25; in.coolant_c=90;
    in.iat_c=30; in.battery_v=13.8F; in.lambda=1;
    const auto first=step(cal,state,in,.01F); if(first.cut_reason!=CutReason::None) return 5;
    const RuntimeState before=state;
    const float nan=std::numeric_limits<float>::quiet_NaN(); const float inf=std::numeric_limits<float>::infinity();
    for(float badDt:{nan,-.01F,.5F}) {const auto bad=step(cal,state,in,badDt);if(bad.cut_reason!=CutReason::InvalidDt||!safe(bad)||!sameState(state,before))return 6;}
    SensorInputs badTps=in;badTps.tps_pct=nan;const auto invalid=step(cal,state,badTps,.01F);if(invalid.cut_reason!=CutReason::InvalidInput||!safe(invalid)||!sameState(state,before))return 7;
    SensorInputs badRpm=in;badRpm.rpm=inf;const auto invalid2=step(cal,state,badRpm,.01F);if(invalid2.cut_reason!=CutReason::InvalidInput||!safe(invalid2)||!sameState(state,before))return 8;
    const auto recovered=step(cal,state,in,.01F);if(recovered.cut_reason!=CutReason::None||state.loop_counter!=before.loop_counter+1)return 9;
    std::cout<<"CXX_SEQUENCE_RECOVERY=PASS invalid=5 valid_recovery=1\n";
    std::cout<<"CXX_MATRIX=PASS vectors="<<total<<" comparable="<<(total-skipped)<<" skipped_bool_type="<<skipped<<"\n";
    return 0;
}
