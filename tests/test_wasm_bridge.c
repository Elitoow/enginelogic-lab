#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void pavi_experience_reset(void);
void pavi_experience_step(float,float,float,float,float,float,float,float,float,int,int,int,int,int,int);
float pavi_get_pulse_ms(void); float pavi_get_duty_pct(void); float pavi_get_advance_deg(void); float pavi_get_dwell_ms(void);
float pavi_get_idle_pct(void); float pavi_get_boost_pwm_pct(void); float pavi_get_calculated_load_pct(void);
int pavi_get_fuel_pump(void); int pavi_get_fan(void); int pavi_get_injectors_enabled(void); int pavi_get_ignition_enabled(void);
int pavi_get_launch_active(void); int pavi_get_warning(void); int pavi_get_cut_reason(void); int pavi_get_loop_counter_low(void);
int pavi_get_fan_latched(void); int pavi_get_fuel_pump_prime(void); float pavi_get_ignition_on_seconds(void);

static int split(char* line,char* fields[],int cap){int n=0;char* p=line;while(*p&&n<cap){char* comma;char* end;fields[n++]=p;comma=strchr(p,',');if(comma){*comma='\0';p=comma+1;}else{end=p+strlen(p);while(end>p&&(end[-1]=='\r'||end[-1]=='\n'))*--end='\0';break;}}return n;}
static float number(const char* s){if(strcmp(s,"nan")==0)return NAN;if(strcmp(s,"inf")==0)return INFINITY;if(strcmp(s,"-inf")==0)return -INFINITY;return strtof(s,NULL);}
static int integer(const char* s){return (int)strtol(s,NULL,10);}
static int expected(const char* name){if(strncmp(name,"dt_",3)==0&&strcmp(name,"dt_zero")!=0&&strcmp(name,"dt_max")!=0)return 8;if(strcmp(name,"sensor_fault")==0)return 5;if(strcmp(name,"bounds_low")==0)return 1;if(strcmp(name,"bounds_high")==0)return 4;if(strcmp(name,"valid")==0||strcmp(name,"valid_recovery")==0||strcmp(name,"dt_zero")==0||strcmp(name,"dt_max")==0)return 0;return 7;}
int main(int argc,char**argv){FILE* f;char line[512];unsigned int line_no=0;if(argc!=2)return 90;f=fopen(argv[1],"rb");if(!f)return 91;
 while(fgets(line,sizeof(line),f)){char* x[16];int n,want;float pulse,duty,advance,dwell,idle,boost,load;int pump,fan,inj,ign,launch,warn,fan_latched,prime,loop;float seconds; if(line[0]==10||line[0]==13)continue;if(line_no++==0)continue;n=split(line,x,16);if(n!=16)return 92;
  pavi_experience_reset();pavi_experience_step(number(x[1]),number(x[2]),number(x[3]),number(x[4]),number(x[5]),number(x[6]),number(x[7]),number(x[8]),number(x[9]),integer(x[10]),integer(x[11]),integer(x[12]),integer(x[13]),integer(x[14]),integer(x[15]));
  pulse=pavi_get_pulse_ms();duty=pavi_get_duty_pct();advance=pavi_get_advance_deg();dwell=pavi_get_dwell_ms();idle=pavi_get_idle_pct();boost=pavi_get_boost_pwm_pct();load=pavi_get_calculated_load_pct();pump=pavi_get_fuel_pump();fan=pavi_get_fan();inj=pavi_get_injectors_enabled();ign=pavi_get_ignition_enabled();launch=pavi_get_launch_active();warn=pavi_get_warning();fan_latched=pavi_get_fan_latched();prime=pavi_get_fuel_pump_prime();seconds=pavi_get_ignition_on_seconds();loop=pavi_get_loop_counter_low();want=expected(x[0]);
  if(pavi_get_cut_reason()!=want){fprintf(stderr,"%s: expected diagnostic %d got %d\n",x[0],want,pavi_get_cut_reason());return 1;}
  if(!isfinite(pulse)||!isfinite(duty)||!isfinite(advance)||!isfinite(dwell)||!isfinite(idle)||!isfinite(boost)||!isfinite(load)){fprintf(stderr,"%s: nonfinite output\n",x[0]);return 2;}
  if((want==7||want==8)&&(pulse!=0||duty!=0||advance!=0||dwell!=0||idle!=0||boost!=0||load!=0||pump||fan||inj||ign||launch||!warn||fan_latched||prime||seconds!=0||loop!=0)){fprintf(stderr,"%s: fail-safe output/state mismatch\n",x[0]);return 3;}
  printf("%s,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%d\n",x[0],pavi_get_cut_reason(),pulse,duty,advance,dwell,idle,boost,load,pump,fan,inj,ign,launch,warn,fan_latched,prime,seconds,loop);
 }
 fclose(f);printf("WASM_BRIDGE_NATIVE=PASS vectors=%u\n",line_no-1U);return 0;
}
