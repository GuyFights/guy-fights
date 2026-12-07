// Session 123: the simulation's math. Three things are checked: the bundled functions are right (close to the platform's),
// they give the same bits on every compiler and processor (one fixed number for all their results), and no simulation file
// calls the platform's math directly.
#include "Math/Deterministic.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <regex>
#include <sstream>
#include <string>
namespace {
// The fingerprint of every result below. It is the same on every platform; a different value means the math differs there.
constexpr std::uint64_t expectedResults=13727314491496400206ULL;
std::uint64_t state=12345;
double unit(){state=state*6364136223846793005ULL+1442695040888963407ULL;return double(std::uint32_t(state>>32))/4294967296.0;}
}
int main(int argc,char** argv){
 int checks=0,failed=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok){++failed;std::cerr<<"FAIL "<<message<<'\n';}};
 namespace dm=gf::dm;
 std::uint64_t all=14695981039346656037ULL;double worst=0;
 // One fingerprint per function too, so a platform that differs shows which function it is.
 const char* names[]={"sin","cos","tan","asin","atan","atan2","exp","expm1","log","log2","pow","pow2","hypot","fmod"};std::uint64_t each[14];for(auto& e:each)e=14695981039346656037ULL;int which=0;
 // A NaN made by arithmetic (inf - inf) has no fixed sign or payload: x86 gives the negative one, ARM the positive one.
 // Every NaN counts as the same value; all other results are compared bit for bit.
 auto take=[&](double mine,double platform){std::uint64_t bits;std::memcpy(&bits,&mine,8);if(std::isnan(mine))bits=0x7ff8000000000000ULL;for(int i=0;i<8;++i){all^=(bits>>(i*8))&255;all*=1099511628211ULL;each[which]^=(bits>>(i*8))&255;each[which]*=1099511628211ULL;}which=(which+1)%14;
  if(std::isfinite(mine)&&std::isfinite(platform)){const double ulp=std::nextafter(std::abs(platform),std::numeric_limits<double>::infinity())-std::abs(platform);worst=std::max(worst,std::abs(mine-platform)/ulp);}
  else check(std::isnan(mine)==std::isnan(platform)&&(std::isnan(mine)||mine==platform),"special value");};
 for(int i=0;i<200000;++i){const double a=(unit()-.5)*(i%2?2000.0:12.0),b=(unit()-.5)*(i%3?2000.0:12.0),p=unit()*10,u=unit()*2-1;
  take(dm::sin(a),std::sin(a));take(dm::cos(a),std::cos(a));take(dm::tan(u),std::tan(u));take(dm::asin(u),std::asin(u));take(dm::atan(a),std::atan(a));take(dm::atan2(a,b),std::atan2(a,b));
  take(dm::exp(b/200),std::exp(b/200));take(dm::expm1(-p),std::expm1(-p));take(dm::log(p+1e-9),std::log(p+1e-9));take(dm::log2(p+1e-9),std::log2(p+1e-9));
  take(dm::pow(.55,p),std::pow(.55,p));take(dm::pow(p,b/400),std::pow(p,b/400));take(dm::hypot(a,b),std::hypot(a,b));take(dm::fmod(a,p+.01),std::fmod(a,p+.01));}
 for(int f=0;f<14;++f)std::cout<<"fingerprint "<<names[f]<<" "<<each[f]<<"\n";
 // special and very large values
 for(const double v:{0.0,-0.0,1.0,-1.0,1e-310,1e22,1e300,-1e300,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){
  take(dm::sin(v),std::sin(v));take(dm::cos(v),std::cos(v));take(dm::atan2(v,1.0),std::atan2(v,1.0));take(dm::exp(v),std::exp(v));take(dm::pow(v,2.0),std::pow(v,2.0));take(dm::hypot(v,3.0),std::hypot(v,3.0));}
 check(worst<=4,"results are within 4 units in the last place of the platform's (worst "+std::to_string(worst)+")");
 std::cout<<"math results fingerprint "<<all<<", worst difference from this platform "<<worst<<" ulp\n";
 check(all==expectedResults,"the math gives the expected bits on this platform (got "+std::to_string(all)+")");
 // No simulation file may call the platform's math. The listed files only draw or write text.
 if(argc>1){
  const std::regex call(R"(std::(sin|cos|tan|asin|acos|atan|atan2|sinh|cosh|tanh|exp|exp2|expm1|log|log2|log10|log1p|pow|hypot|cbrt|fmod|remainder|fma|lerp|sinf|cosf|powf)\s*\()");
  int files=0;
  for(const char* folder:{"AI","Achievements","Areas","Challenges","Gameplay","Guys","Henchmen","Physics","Core"}){
   for(const auto& entry:std::filesystem::recursive_directory_iterator(std::filesystem::path(argv[1])/"Shared"/folder)){
    const auto name=entry.path().filename().string(),ext=entry.path().extension().string();if(ext!=".cpp"&&ext!=".hpp")continue;
    if(name=="Particles.hpp"||name=="Describe.hpp"||name=="BoxingLayout.hpp"||name=="ReferenceLayout.hpp"||name=="Application.cpp"||name=="Bench.hpp")continue;
    ++files;std::ifstream in(entry.path());std::string line;for(int n=1;std::getline(in,line);++n){
     if(name=="DealerLayout.hpp"&&line.find("struct Flip")!=std::string::npos)continue;   // the card's flip is drawing
     check(!std::regex_search(line,call),"platform math in "+name+" line "+std::to_string(n));}}}
  check(files>40,"the simulation files were searched");}
 std::cout<<checks<<" deterministic math checks, "<<failed<<" failed\n";return failed?1:0;}
