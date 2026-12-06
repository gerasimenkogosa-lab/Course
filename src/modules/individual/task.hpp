#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <utility>
#include <vector>
#include "../../lib/httplib.h"
#include "../../database.hpp"
#include "../../json.hpp"
#include "../../routes/auth.hpp"
#include "variant_mine.hpp"
namespace Individual {
using namespace std; using namespace httplib;
struct TestCase { string group,name; bool ok; };
inline vector<TestCase> run_variant_tests() {
 using namespace TaskVariant; using dispersion::VarianceType;
 auto make=[](vector<long double>d,VarianceType ty=VarianceType::Sample){Input i;i.data=std::move(d);i.variance_type=ty;return i;};
 auto near=[](long double a,long double b,long double e=1e-10L){return std::fabs(a-b)<=e;};
 vector<long double>x{2,4,4,4,5,5,7,9},ones{1,1,1,1};
 auto pop=calculate(make(x,VarianceType::Population)),sam=calculate(make(x,VarianceType::Sample));
 auto cp=calculate(make(ones,VarianceType::Population)),cs=calculate(make(ones,VarianceType::Sample));
 vector<TestCase>t;
 t.push_back({"correct","Генеральный контрольный пример",near(pop.metrics.variance,4)&&near(pop.metrics.standard_deviation,2)&&near(pop.metrics.range,7)});
 t.push_back({"correct","Выборочная формула 32/7",near(sam.metrics.variance,32.0L/7)});
 t.push_back({"correct","Постоянный массив генеральный",near(cp.metrics.variance,0)&&near(cp.metrics.range,0)});
 t.push_back({"correct","Постоянный массив выборочный",near(cs.metrics.variance,0)&&near(cs.metrics.standard_deviation,0)});
 t.push_back({"boundary","Минимум два элемента",validate(make({3,5})).empty()});
 t.push_back({"boundary","Максимум 10000 элементов",validate(make(vector<long double>(dispersion::MAX_ELEMENTS,2))).empty()});
 t.push_back({"invalid","Один элемент",!validate(make({5})).empty()});
 t.push_back({"invalid","Пустой массив",!validate(make({})).empty()});
 t.push_back({"invalid","10001 элементов",!validate(make(vector<long double>(dispersion::MAX_ELEMENTS+1,0))).empty()});
 t.push_back({"boundary","Нижняя граница",validate(make({dispersion::MIN_VALUE,0})).empty()});
 t.push_back({"boundary","Верхняя граница",validate(make({0,dispersion::MAX_VALUE})).empty()});
 t.push_back({"invalid","Ниже нижней границы",!validate(make({dispersion::MIN_VALUE-1,0})).empty()});
 t.push_back({"invalid","Выше верхней границы",!validate(make({0,dispersion::MAX_VALUE+1})).empty()});
 t.push_back({"invalid","Бесконечность",!validate(make({0,numeric_limits<long double>::infinity()})).empty()});
 auto neg=calculate(make({-3,-1,-2},VarianceType::Population));
 t.push_back({"correct","Отрицательные значения",near(neg.metrics.mean,-2)&&near(neg.metrics.variance,2.0L/3)&&near(neg.metrics.range,2)});
 auto frac=calculate(make({1.5L,2.5L,3.5L},VarianceType::Population));
 t.push_back({"correct","Дробные значения",near(frac.metrics.mean,2.5L)&&near(frac.metrics.variance,2.0L/3)});
 auto off=calculate(make({999999999.0L,1000000000.0L,999999998.0L},VarianceType::Population));
 t.push_back({"correct","Численная устойчивость",near(off.metrics.mean,999999999.0L)&&near(off.metrics.variance,2.0L/3,1e-8L)});
 auto span=calculate(make({dispersion::MIN_VALUE,dispersion::MAX_VALUE},VarianceType::Population));
 t.push_back({"boundary","Максимальный размах",near(span.metrics.range,2e9L)});
 string out=to_json(pop);
 t.push_back({"correct","Формат выходных показателей",out.find("Стандартное отклонение: 2.00")!=string::npos&&out.find("Дисперсия: 4.00")!=string::npos&&out.find("Размах: 7")!=string::npos});
 t.push_back({"invalid","Неизвестный тип",!validate(parse("{\"data\":[1,2],\"variance_type\":\"other\"}")).empty()});
 return t;
}
inline void init_routes(Server&svr) {
 svr.Post("/api/v1.1/works/calc-individual",[](const Request&req,Response&res){
  string role,name;int uid=Auth::auth(req,role,name);if(!uid){res.status=401;return;}
  auto in=TaskVariant::parse(req.body);string err=TaskVariant::validate(in);
  if(!err.empty()){write_log("VALIDATION","variant 47 by "+name+": "+err);JObj e;e.str("error",err);res.status=400;res.set_content(e.str(),"application/json");return;}
  string result=TaskVariant::to_json(TaskVariant::calculate(in));
  if(!db_run("INSERT INTO works (user_id,datetime,input_json,result_json) VALUES (?,?,?,?);",{to_string(uid),now_iso(),req.body,result})){
   JObj e;e.str("error","failed to save calculation");res.status=500;res.set_content(e.str(),"application/json");return;}
  res.set_content(result,"application/json");
 });
 svr.Get("/api/v1.1/works/history-individual",[](const Request&req,Response&res){
  string role,name;int uid=Auth::auth(req,role,name);if(!uid){res.status=401;return;}
  int limit=MAX_HISTORY_LIMIT;if(req.has_param("limit")){try{limit=max(1,min(stoi(req.get_param_value("limit")),MAX_HISTORY_LIMIT));}catch(...){limit=MAX_HISTORY_LIMIT;}}
  JArr a;auto rows=db_all("SELECT id,datetime,input_json,result_json FROM works WHERE user_id=? AND result_json LIKE ? ORDER BY id DESC LIMIT ?;",{to_string(uid),"%standard_deviation%",to_string(limit)});
  for(const auto&r:rows){JObj o;o.int_("id",stoll(r[0]));o.str("datetime",r[1]);o.raw("input",r[2]);o.raw("result",r[3]);a.add(o.str());}
  res.set_content(a.str(),"application/json");
 });
 svr.Get("/api/v1.1/admin/run-tests-individual",[](const Request&req,Response&res){
  string role,name;int uid=Auth::auth(req,role,name);if(!uid){res.status=401;return;}if(!Auth::admin(role)){res.status=403;return;}
  auto tests=run_variant_tests();int passed=0;JArr cases;
  for(size_t i=0;i<tests.size();++i){if(tests[i].ok)++passed;JObj t;t.int_("tc_id",static_cast<long long>(i+1));t.str("group",tests[i].group);t.str("name",tests[i].name);t.str("status",tests[i].ok?"PASSED":"FAILED");cases.add(t.str());}
  JObj report;report.str("module","Модуль анализа мер дисперсии (вариант 47)");report.str("status",passed==static_cast<int>(tests.size())?"success":"failed");report.int_("total_tests",static_cast<long long>(tests.size()));report.int_("passed",passed);report.int_("failed",static_cast<long long>(tests.size())-passed);report.raw("test_cases",cases.str());res.set_content(report.str(),"application/json");
 });
}
} // namespace Individual
