#pragma once
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include "../../json.hpp"
#include "../../../include/dispersion.hpp"
namespace TaskVariant {
struct Input {
 std::vector<long double> data;
 dispersion::VarianceType variance_type=dispersion::VarianceType::Sample;
 std::string parse_error;
};
struct Output { dispersion::Result metrics{}; dispersion::VarianceType variance_type=dispersion::VarianceType::Sample; };
namespace detail {
inline void skip_ws(const std::string&s,std::size_t&p){while(p<s.size()&&std::isspace(static_cast<unsigned char>(s[p])))++p;}
inline std::size_t key_pos(const std::string&s,const std::string&k,const std::string&a={}) {
 auto p=s.find("\""+k+"\""); if(p==std::string::npos&&!a.empty())p=s.find("\""+a+"\""); return p;
}
inline bool read_array(const std::string&body,std::vector<long double>&values,std::string&error) {
 std::size_t p=key_pos(body,"data","данные");
 if(p==std::string::npos){error="missing field: data";return false;}
 p=body.find(':',p); if(p==std::string::npos){error="data must be an array";return false;}
 ++p;skip_ws(body,p);if(p>=body.size()||body[p]!='['){error="data must be an array";return false;}
 ++p;skip_ws(body,p);values.clear();if(p<body.size()&&body[p]==']'){++p;return true;}
 while(p<body.size()) {
  char*end=nullptr;const char*begin=body.c_str()+p;long double v=std::strtold(begin,&end);
  if(end==begin||!std::isfinite(v)){error="all data elements must be finite JSON numbers";return false;}
  p+=static_cast<std::size_t>(end-begin);values.push_back(v);skip_ws(body,p);
  if(p>=body.size()){error="unterminated data array";return false;}
  if(body[p]==']'){++p;return true;}
  if(body[p]!=','){error="expected comma or closing bracket in data array";return false;}
  ++p;skip_ws(body,p);if(p>=body.size()||body[p]==']'){error="trailing comma in data array";return false;}
 }
 error="unterminated data array";return false;
}
inline bool read_type(const std::string&body,std::string&value,bool&found) {
 std::size_t p=key_pos(body,"variance_type","тип_дисперсии");found=p!=std::string::npos;if(!found)return true;
 p=body.find(':',p);if(p==std::string::npos)return false;++p;skip_ws(body,p);
 if(p>=body.size()||body[p]!='"')return false;++p;value.clear();
 while(p<body.size()){char c=body[p++];if(c=='"')return true;if(c=='\\'){if(p>=body.size())return false;c=body[p++];if(c!='"'&&c!='\\'&&c!='/')return false;}value+=c;}
 return false;
}
}
inline Input parse(const std::string&body) {
 Input in{};auto first=body.find_first_not_of(" \t\r\n"),last=body.find_last_not_of(" \t\r\n");
 if(first==std::string::npos||body[first]!='{'||last==std::string::npos||body[last]!='}') {in.parse_error="request body must be a JSON object";return in;}
 if(!detail::read_array(body,in.data,in.parse_error))return in;
 std::string type;bool found=false;if(!detail::read_type(body,type,found)){in.parse_error="variance_type must be a string";return in;}
 if(found){if(type=="sample"||type=="выборочная")in.variance_type=dispersion::VarianceType::Sample;
 else if(type=="population"||type=="генеральная")in.variance_type=dispersion::VarianceType::Population;
 else in.parse_error="variance_type must be sample or population";}
 return in;
}
inline std::string validate(const Input&in) {
 if(!in.parse_error.empty())return in.parse_error;
 dispersion::Input core;core.values=in.data;core.type=in.variance_type;return dispersion::validate(core);
}
inline Output calculate(const Input&in) {
 dispersion::Input core;core.values=in.data;core.type=in.variance_type;
 Output out{};out.metrics=dispersion::calculate(core);out.variance_type=in.variance_type;return out;
}
inline std::string to_json(const Output&out) {
 JObj j;
 j.str("standard_deviation","Стандартное отклонение: "+dispersion::fixed2(out.metrics.standard_deviation));
 j.str("variance","Дисперсия: "+dispersion::fixed2(out.metrics.variance));
 j.str("range","Размах: "+dispersion::compact_number(out.metrics.range));
 j.str("variance_type",out.variance_type==dispersion::VarianceType::Population?"генеральная":"выборочная");
 return j.str();
}
} // namespace TaskVariant
