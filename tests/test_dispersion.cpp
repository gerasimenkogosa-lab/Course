#include "dispersion.hpp"
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
struct Test{std::string name;std::function<bool()>run;};
bool near(long double a,long double b,long double e=1e-10L){return std::fabs(a-b)<=e;}
int main(){using namespace dispersion;const std::vector<long double>x{2,4,4,4,5,5,7,9},ones{1,1,1,1};std::vector<Test>t;
t.push_back({"Генеральный пример",[&]{auto r=calculate({x,VarianceType::Population});return near(r.variance,4)&&near(r.standard_deviation,2)&&near(r.range,7);}});
t.push_back({"Выборочная формула 32/7",[&]{return near(calculate({x,VarianceType::Sample}).variance,32.0L/7);}});
t.push_back({"Постоянный массив генеральный",[&]{return near(calculate({ones,VarianceType::Population}).variance,0);}});
t.push_back({"Постоянный массив выборочный",[&]{return near(calculate({ones,VarianceType::Sample}).variance,0);}});
t.push_back({"Минимум два значения",[&]{return validate({{3,5},VarianceType::Sample}).empty();}});
t.push_back({"Максимум 10000",[&]{return validate({std::vector<long double>(MAX_ELEMENTS,2),VarianceType::Sample}).empty();}});
t.push_back({"Один элемент",[&]{return !validate({{5},VarianceType::Sample}).empty();}});
t.push_back({"Пустой массив",[&]{return !validate({{},VarianceType::Sample}).empty();}});
t.push_back({"10001 элементов",[&]{return !validate({std::vector<long double>(MAX_ELEMENTS+1,0),VarianceType::Sample}).empty();}});
t.push_back({"Нижняя граница",[&]{return validate({{MIN_VALUE,0},VarianceType::Sample}).empty();}});
t.push_back({"Верхняя граница",[&]{return validate({{0,MAX_VALUE},VarianceType::Sample}).empty();}});
t.push_back({"Ниже нижней границы",[&]{return !validate({{MIN_VALUE-1,0},VarianceType::Sample}).empty();}});
t.push_back({"Выше верхней границы",[&]{return !validate({{0,MAX_VALUE+1},VarianceType::Sample}).empty();}});
t.push_back({"Бесконечность",[&]{return !validate({{0,std::numeric_limits<long double>::infinity()},VarianceType::Sample}).empty();}});
t.push_back({"Отрицательные значения",[&]{auto r=calculate({{-3,-1,-2},VarianceType::Population});return near(r.mean,-2)&&near(r.variance,2.0L/3)&&near(r.range,2);}});
t.push_back({"Дробные значения",[&]{auto r=calculate({{1.5L,2.5L,3.5L},VarianceType::Population});return near(r.mean,2.5L)&&near(r.variance,2.0L/3);}});
t.push_back({"Устойчивость большого среднего",[&]{auto r=calculate({{999999999.0L,1000000000.0L,999999998.0L},VarianceType::Population});return near(r.mean,999999999.0L)&&near(r.variance,2.0L/3,1e-8L);}});
t.push_back({"Максимальный размах",[&]{return near(calculate({{MIN_VALUE,MAX_VALUE},VarianceType::Population}).range,2e9L);}});
t.push_back({"Формат вывода",[&]{auto s=format(calculate({x,VarianceType::Population}));return s.find("Стандартное отклонение: 2.00")!=std::string::npos&&s.find("Дисперсия: 4.00")!=std::string::npos&&s.find("Размах: 7")!=std::string::npos;}});
t.push_back({"Делитель n-1",[&]{return near(calculate({{1,3},VarianceType::Sample}).variance,2);}});
std::size_t pass=0;for(std::size_t i=0;i<t.size();++i){bool ok=t[i].run();if(ok)++pass;std::cout<<(ok?"[PASS] ":"[FAIL] ")<<i+1<<". "<<t[i].name<<"\n";}std::cout<<"ИТОГО: "<<pass<<"/"<<t.size()<<" тестов пройдено\n";return pass==t.size()?0:1;}
