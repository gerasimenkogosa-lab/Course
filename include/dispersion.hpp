#pragma once
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
namespace dispersion {
enum class VarianceType { Population, Sample };
struct Input { std::vector<long double> values; VarianceType type=VarianceType::Sample; };
struct Result {
 long double mean=0, variance=0, standard_deviation=0, range=0, minimum=0, maximum=0;
};
inline constexpr std::size_t MIN_ELEMENTS=2, MAX_ELEMENTS=10000;
inline constexpr long double MIN_VALUE=-1000000000.0L, MAX_VALUE=1000000000.0L;
inline std::string validate(const Input& in) {
 if(in.values.size()<MIN_ELEMENTS) return "Количество элементов должно быть не меньше 2";
 if(in.values.size()>MAX_ELEMENTS) return "Количество элементов должно быть не больше 10000";
 for(auto x:in.values) {
  if(!std::isfinite(x)) return "Все элементы должны быть конечными числами";
  if(x<MIN_VALUE||x>MAX_VALUE) return "Значения должны находиться в диапазоне [-1000000000; 1000000000]";
 }
 return {};
}
inline Result calculate(const Input& in) {
 Result r{}; r.minimum=in.values.front(); r.maximum=in.values.front();
 long double mean=0,m2=0; std::size_t n=0;
 for(auto x:in.values) {
  ++n; const long double d=x-mean; mean+=d/static_cast<long double>(n);
  m2+=d*(x-mean); if(x<r.minimum)r.minimum=x; if(x>r.maximum)r.maximum=x;
 }
 const long double div=in.type==VarianceType::Population?static_cast<long double>(n):static_cast<long double>(n-1);
 r.mean=mean; r.variance=m2/div; if(r.variance<0&&r.variance>-1e-18L)r.variance=0;
 r.standard_deviation=std::sqrt(r.variance); r.range=r.maximum-r.minimum; return r;
}
inline std::string fixed2(long double x) { std::ostringstream s; s<<std::fixed<<std::setprecision(2)<<x; return s.str(); }
inline std::string compact_number(long double x) { if(x==0)return "0"; std::ostringstream s; s<<std::setprecision(15)<<std::defaultfloat<<x; return s.str(); }
inline std::string format(const Result& r) {
 return "Стандартное отклонение: "+fixed2(r.standard_deviation)+"\nДисперсия: "+fixed2(r.variance)+"\nРазмах: "+compact_number(r.range);
}
} // namespace dispersion
