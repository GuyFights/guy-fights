#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
// Small strict JSON reader and writer for mod manifests. Data only: nothing here evaluates anything.
namespace gf::json {
struct Value {
 enum class Type {Null,Bool,Number,String,Array,Object} type{Type::Null};
 bool boolean{};double number{};std::string string;std::vector<Value> array;std::vector<std::pair<std::string,Value>> object;
 bool isNull()const{return type==Type::Null;}bool isObject()const{return type==Type::Object;}bool isArray()const{return type==Type::Array;}bool isString()const{return type==Type::String;}bool isNumber()const{return type==Type::Number;}bool isBool()const{return type==Type::Bool;}
 const Value* find(const std::string& key)const{if(type!=Type::Object)return nullptr;for(const auto& [k,v]:object)if(k==key)return &v;return nullptr;}
 Value& set(const std::string& key,Value value){type=Type::Object;for(auto& [k,v]:object)if(k==key){v=std::move(value);return v;}object.emplace_back(key,std::move(value));return object.back().second;}
 void push(Value value){type=Type::Array;array.push_back(std::move(value));}
 static Value make(double n){Value v;v.type=Type::Number;v.number=n;return v;}static Value make(int n){return make(double(n));}static Value make(bool b){Value v;v.type=Type::Bool;v.boolean=b;return v;}
 static Value make(std::string s){Value v;v.type=Type::String;v.string=std::move(s);return v;}static Value make(const char* s){return make(std::string(s));}
 static Value makeObject(){Value v;v.type=Type::Object;return v;}static Value makeArray(){Value v;v.type=Type::Array;return v;}
};
struct ParseError:std::runtime_error {using std::runtime_error::runtime_error;};
namespace detail {
struct Reader {
 const std::string& s;std::size_t i{};int depth{};std::size_t nodes{};
 [[noreturn]] void fail(const char* m)const{throw ParseError(m);}
 void space(){while(i<s.size()&&(s[i]==' '||s[i]=='\t'||s[i]=='\n'||s[i]=='\r'))++i;}
 static void utf8(std::string& out,unsigned c){if(c<0x80)out+=char(c);else if(c<0x800){out+=char(0xC0|(c>>6));out+=char(0x80|(c&63));}else if(c<0x10000){out+=char(0xE0|(c>>12));out+=char(0x80|((c>>6)&63));out+=char(0x80|(c&63));}else{out+=char(0xF0|(c>>18));out+=char(0x80|((c>>12)&63));out+=char(0x80|((c>>6)&63));out+=char(0x80|(c&63));}}
 unsigned hex4(){if(i+4>s.size())fail("Bad escape.");unsigned v=0;for(int k=0;k<4;++k){const char c=s[i++];v<<=4;if(c>='0'&&c<='9')v|=unsigned(c-'0');else if(c>='a'&&c<='f')v|=unsigned(c-'a'+10);else if(c>='A'&&c<='F')v|=unsigned(c-'A'+10);else fail("Bad escape.");}return v;}
 std::string str(){if(s[i]!='"')fail("Expected a string.");++i;std::string out;while(true){if(i>=s.size())fail("Unterminated string.");const char c=s[i++];if(c=='"')break;if(static_cast<unsigned char>(c)<0x20)fail("Control character in string.");if(c!='\\'){out+=c;continue;}if(i>=s.size())fail("Bad escape.");const char e=s[i++];
   switch(e){case '"':out+='"';break;case '\\':out+='\\';break;case '/':out+='/';break;case 'b':out+='\b';break;case 'f':out+='\f';break;case 'n':out+='\n';break;case 'r':out+='\r';break;case 't':out+='\t';break;
    case 'u':{unsigned c1=hex4();if(c1>=0xD800&&c1<0xDC00){if(i+1<s.size()&&s[i]=='\\'&&s[i+1]=='u'){i+=2;const unsigned c2=hex4();if(c2<0xDC00||c2>0xDFFF)fail("Bad surrogate.");c1=0x10000+((c1-0xD800)<<10)+(c2-0xDC00);}else fail("Bad surrogate.");}else if(c1>=0xDC00&&c1<=0xDFFF)fail("Bad surrogate.");utf8(out,c1);break;}
    default:fail("Bad escape.");}}return out;}
 Value value(){if(++nodes>200000)fail("Too many values.");if(++depth>64)fail("Nested too deeply.");space();if(i>=s.size())fail("Unexpected end.");Value v;const char c=s[i];
  if(c=='{'){++i;v.type=Value::Type::Object;space();if(i<s.size()&&s[i]=='}')++i;else while(true){space();if(i>=s.size())fail("Unexpected end.");auto key=str();space();if(i>=s.size()||s[i]!=':')fail("Expected a colon.");++i;auto item=value();if(v.find(key))fail("Duplicate key.");v.object.emplace_back(std::move(key),std::move(item));space();if(i<s.size()&&s[i]==','){++i;continue;}if(i<s.size()&&s[i]=='}'){++i;break;}fail("Expected a comma or brace.");}}
  else if(c=='['){++i;v.type=Value::Type::Array;space();if(i<s.size()&&s[i]==']')++i;else while(true){v.array.push_back(value());space();if(i<s.size()&&s[i]==','){++i;continue;}if(i<s.size()&&s[i]==']'){++i;break;}fail("Expected a comma or bracket.");}}
  else if(c=='"'){v.type=Value::Type::String;v.string=str();}
  else if(s.compare(i,4,"true")==0){i+=4;v.type=Value::Type::Bool;v.boolean=true;}else if(s.compare(i,5,"false")==0){i+=5;v.type=Value::Type::Bool;}else if(s.compare(i,4,"null")==0){i+=4;}
  else if(c=='-'||(c>='0'&&c<='9')){const std::size_t start=i;if(s[i]=='-')++i;if(i>=s.size()||s[i]<'0'||s[i]>'9')fail("Bad number.");if(s[i]=='0')++i;else while(i<s.size()&&s[i]>='0'&&s[i]<='9')++i;if(i<s.size()&&s[i]=='.'){++i;if(i>=s.size()||s[i]<'0'||s[i]>'9')fail("Bad number.");while(i<s.size()&&s[i]>='0'&&s[i]<='9')++i;}if(i<s.size()&&(s[i]=='e'||s[i]=='E')){++i;if(i<s.size()&&(s[i]=='+'||s[i]=='-'))++i;if(i>=s.size()||s[i]<'0'||s[i]>'9')fail("Bad number.");while(i<s.size()&&s[i]>='0'&&s[i]<='9')++i;}
   v.type=Value::Type::Number;v.number=std::strtod(s.substr(start,i-start).c_str(),nullptr);if(!std::isfinite(v.number))fail("Number out of range.");}
  else fail("Unexpected character.");--depth;return v;}
};
inline void dump(const Value& v,std::string& out,int indent,int level){
 auto pad=[&](int n){if(indent>0){out+='\n';out.append(std::size_t(n*indent),' ');}};
 switch(v.type){case Value::Type::Null:out+="null";break;case Value::Type::Bool:out+=v.boolean?"true":"false";break;
  case Value::Type::Number:{char b[40];if(v.number==std::floor(v.number)&&std::fabs(v.number)<1e15)std::snprintf(b,sizeof b,"%.0f",v.number);else std::snprintf(b,sizeof b,"%.17g",v.number);out+=b;break;}
  case Value::Type::String:{out+='"';for(const unsigned char c:v.string){switch(c){case '"':out+="\\\"";break;case '\\':out+="\\\\";break;case '\n':out+="\\n";break;case '\r':out+="\\r";break;case '\t':out+="\\t";break;default:if(c<0x20){char b[8];std::snprintf(b,sizeof b,"\\u%04x",c);out+=b;}else out+=char(c);}}out+='"';break;}
  case Value::Type::Array:{out+='[';bool first=true;for(const auto& x:v.array){if(!first)out+=',';first=false;pad(level+1);dump(x,out,indent,level+1);}if(!v.array.empty())pad(level);out+=']';break;}
  case Value::Type::Object:{out+='{';bool first=true;for(const auto& [k,x]:v.object){if(!first)out+=',';first=false;pad(level+1);Value key=Value::make(k);dump(key,out,indent,level+1);out+=indent>0?": ":":";dump(x,out,indent,level+1);}if(!v.object.empty())pad(level);out+='}';break;}}}
}
// Throws ParseError. Object keys that could poison a prototype-based reader are refused outright.
inline Value parse(const std::string& text){detail::Reader r{text};Value v=r.value();r.space();if(r.i!=text.size())throw ParseError("Unexpected text after the value.");return v;}
inline bool hasUnsafeKey(const Value& v){if(v.type==Value::Type::Object){for(const auto& [k,x]:v.object)if(k=="__proto__"||k=="constructor"||k=="prototype"||hasUnsafeKey(x))return true;}else if(v.type==Value::Type::Array)for(const auto& x:v.array)if(hasUnsafeKey(x))return true;return false;}
inline std::string dump(const Value& v,int indent=0){std::string out;detail::dump(v,out,indent,0);return out;}
}
