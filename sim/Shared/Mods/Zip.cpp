#include "Mods/Zip.hpp"
#include <array>
#include <cstring>
#include <stdexcept>
namespace gf::zip {
namespace {
// Inflate (RFC 1951), written after the structure of zlib's puff.c; output is capped so a hostile archive cannot expand beyond its declared size.
struct Bits {const unsigned char* in;std::size_t size,at{};unsigned long hold{};int count{};
 int get(int need){while(count<need){if(at>=size)throw std::runtime_error("The archive is damaged (unexpected end of data).");hold|=(unsigned long)in[at++]<<count;count+=8;}const int v=int(hold&((1ul<<need)-1));hold>>=need;count-=need;return v;}};
struct Huffman {std::array<short,16> count{};std::array<short,288> symbol{};
 void build(const short* length,int n){count.fill(0);for(int i=0;i<n;++i)++count[std::size_t(length[i])];std::array<short,16> offset{};for(int l=1;l<15;++l)offset[std::size_t(l+1)]=short(offset[std::size_t(l)]+count[std::size_t(l)]);for(int i=0;i<n;++i)if(length[i])symbol[std::size_t(offset[std::size_t(length[i])]++)]=short(i);}
 int decode(Bits& b)const{int code=0,first=0,index=0;for(int len=1;len<=15;++len){code|=b.get(1);const int c=count[std::size_t(len)];if(code-c<first)return symbol[std::size_t(index+(code-first))];index+=c;first+=c;first<<=1;code<<=1;}throw std::runtime_error("The archive is damaged (bad code).");}};
void inflateBlock(Bits& b,std::string& out,std::size_t cap,const Huffman& lit,const Huffman& dist){
 static const short lbase[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258},lext[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
 static const short dbase[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577},dext[]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
 while(true){int s=lit.decode(b);if(s<256){if(out.size()>=cap)throw std::runtime_error("The archive expands past its declared size.");out+=char(s);}else if(s==256)return;else{s-=257;if(s>=29)throw std::runtime_error("The archive is damaged (bad length).");int len=lbase[s]+b.get(lext[s]);const int ds=dist.decode(b);if(ds>=30)throw std::runtime_error("The archive is damaged (bad distance).");const std::size_t d=std::size_t(dbase[ds]+b.get(dext[ds]));if(d>out.size())throw std::runtime_error("The archive is damaged (distance too far).");if(out.size()+std::size_t(len)>cap)throw std::runtime_error("The archive expands past its declared size.");for(;len>0;--len)out+=out[out.size()-d];}}}
std::string inflate(const unsigned char* data,std::size_t size,std::size_t expected){
 Bits b{data,size};std::string out;out.reserve(expected);int last;
 do{last=b.get(1);const int type=b.get(2);
  if(type==0){b.hold=0;b.count=0;if(b.at+4>size)throw std::runtime_error("The archive is damaged (stored block).");const unsigned len=data[b.at]|(data[b.at+1]<<8),inv=data[b.at+2]|(data[b.at+3]<<8);b.at+=4;if(len!=(~inv&0xFFFFu))throw std::runtime_error("The archive is damaged (stored length).");if(b.at+len>size||out.size()+len>expected)throw std::runtime_error("The archive is damaged (stored data).");out.append(reinterpret_cast<const char*>(data+b.at),len);b.at+=len;}
  else if(type==1){static Huffman lit,dist;static bool ready=false;if(!ready){short l[288];int i=0;for(;i<144;++i)l[i]=8;for(;i<256;++i)l[i]=9;for(;i<280;++i)l[i]=7;for(;i<288;++i)l[i]=8;lit.build(l,288);short d[30];for(i=0;i<30;++i)d[i]=5;dist.build(d,30);ready=true;}inflateBlock(b,out,expected,lit,dist);}
  else if(type==2){const int nlen=b.get(5)+257,ndist=b.get(5)+1,ncode=b.get(4)+4;if(nlen>286||ndist>30)throw std::runtime_error("The archive is damaged (bad counts).");static const short order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};short lengths[320]{};for(int i=0;i<ncode;++i)lengths[order[i]]=short(b.get(3));Huffman lencode;lencode.build(lengths,19);
   short all[320]{};int index=0;while(index<nlen+ndist){int sym=lencode.decode(b);if(sym<16)all[index++]=short(sym);else{int len=0,rep;if(sym==16){if(index==0)throw std::runtime_error("The archive is damaged (repeat).");len=all[index-1];rep=3+b.get(2);}else if(sym==17)rep=3+b.get(3);else rep=11+b.get(7);if(index+rep>nlen+ndist)throw std::runtime_error("The archive is damaged (repeat length).");while(rep--)all[index++]=short(len);}}
   Huffman lit,dist;lit.build(all,nlen);dist.build(all+nlen,ndist);inflateBlock(b,out,expected,lit,dist);}
  else throw std::runtime_error("The archive is damaged (block type).");
 }while(!last);
 return out;}
std::uint32_t le32(const std::string& s,std::size_t at){return std::uint32_t((unsigned char)s[at])|(std::uint32_t((unsigned char)s[at+1])<<8)|(std::uint32_t((unsigned char)s[at+2])<<16)|(std::uint32_t((unsigned char)s[at+3])<<24);}
std::uint16_t le16(const std::string& s,std::size_t at){return std::uint16_t((unsigned char)s[at]|((unsigned char)s[at+1]<<8));}
bool magic(const std::string& s,std::size_t at,unsigned char a,unsigned char b){return at+4<=s.size()&&s[at]=='P'&&s[at+1]=='K'&&(unsigned char)s[at+2]==a&&(unsigned char)s[at+3]==b;}
}
std::uint32_t crc32(const std::string& data){static std::array<std::uint32_t,256> table{};static bool ready=false;if(!ready){for(std::uint32_t i=0;i<256;++i){std::uint32_t c=i;for(int k=0;k<8;++k)c=c&1?0xEDB88320u^(c>>1):c>>1;table[i]=c;}ready=true;}std::uint32_t c=0xFFFFFFFFu;for(unsigned char b:data)c=table[(c^b)&0xFF]^(c>>8);return c^0xFFFFFFFFu;}
bool safePath(const std::string& path){
 if(path.empty()||path.size()>240||path.front()=='/'||path.back()=='/')return false;if(path.find('\\')!=std::string::npos||path.find(':')!=std::string::npos)return false;
 for(unsigned char c:path)if(c<0x20||c==0x7F)return false;
 std::size_t start=0;while(start<=path.size()){const auto end=path.find('/',start);const auto part=path.substr(start,end==std::string::npos?std::string::npos:end-start);if(part.empty()||part=="."||part=="..")return false;if(end==std::string::npos)break;start=end+1;}return true;}
std::vector<Entry> read(const std::string& bytes,const Limits& limits){
 if(bytes.size()>limits.archive)throw std::runtime_error("The archive is too large.");
 if(bytes.size()<22)throw std::runtime_error("The file must be a ZIP archive.");
 std::size_t end=std::string::npos;for(std::size_t i=bytes.size()-22;;--i){if(magic(bytes,i,5,6)){end=i;break;}if(i==0||bytes.size()-i>22+65535)break;}
 if(end==std::string::npos)throw std::runtime_error("The file must be a ZIP archive.");
 const std::size_t count=le16(bytes,end+10),directory=le32(bytes,end+16),dirSize=le32(bytes,end+12);
 if(count>limits.entries)throw std::runtime_error("The archive has too many files.");if(directory>bytes.size()||directory+dirSize>end)throw std::runtime_error("The archive is damaged (directory).");
 std::vector<Entry> out;std::size_t at=directory,total=0;
 for(std::size_t n=0;n<count;++n){
  if(at+46>bytes.size()||!magic(bytes,at,1,2))throw std::runtime_error("The archive is damaged (entry).");
  const unsigned flags=le16(bytes,at+8),method=le16(bytes,at+10);const std::uint32_t crc=le32(bytes,at+16),csize=le32(bytes,at+20),usize=le32(bytes,at+24);const std::size_t nameLen=le16(bytes,at+28),extra=le16(bytes,at+30),comment=le16(bytes,at+32),local=le32(bytes,at+42);
  if(at+46+nameLen>bytes.size())throw std::runtime_error("The archive is damaged (name).");std::string name=bytes.substr(at+46,nameLen);at+=46+nameLen+extra+comment;
  if(name.empty()||name.back()=='/')continue;
  if(!limits.only.empty()&&(name.size()<limits.only.size()||name.compare(name.size()-limits.only.size(),limits.only.size(),limits.only)!=0))continue;
  if(flags&1)throw std::runtime_error("Encrypted archives are not supported.");
  if(!safePath(name))throw std::runtime_error("The archive contains an unsafe path: "+name);
  if(usize>limits.file)throw std::runtime_error("A file in the archive is too large: "+name);total+=usize;if(total>limits.total)throw std::runtime_error("The archive expands to too much data.");
  if(local+30>bytes.size()||!magic(bytes,local,3,4))throw std::runtime_error("The archive is damaged (local header).");
  const std::size_t dataAt=local+30+le16(bytes,local+26)+le16(bytes,local+28);if(dataAt+csize>bytes.size())throw std::runtime_error("The archive is damaged (data).");
  Entry e;e.path=name;
  if(method==0){if(csize!=usize)throw std::runtime_error("The archive is damaged (size).");e.bytes=bytes.substr(dataAt,csize);}
  else if(method==8)e.bytes=inflate(reinterpret_cast<const unsigned char*>(bytes.data())+dataAt,csize,usize);
  else throw std::runtime_error("The archive uses an unsupported compression method.");
  if(e.bytes.size()!=usize||crc32(e.bytes)!=crc)throw std::runtime_error("The archive is damaged (checksum): "+name);
  for(const auto& other:out)if(other.path==name)throw std::runtime_error("The archive lists a file twice: "+name);
  out.push_back(std::move(e));}
 return out;}
std::string write(const std::vector<Entry>& entries){
 std::string out,directory;auto p16=[](std::string& s,unsigned v){s+=char(v&255);s+=char((v>>8)&255);};auto p32=[](std::string& s,std::uint32_t v){for(int i=0;i<4;++i)s+=char((v>>(8*i))&255);};
 auto sig=[](std::string& s,unsigned char a,unsigned char b){s+='P';s+='K';s+=char(a);s+=char(b);};
 for(const auto& e:entries){const std::uint32_t crc=crc32(e.bytes),offset=std::uint32_t(out.size());
  sig(out,3,4);p16(out,20);p16(out,0x0800);p16(out,0);p16(out,0);p16(out,0x21);p32(out,crc);p32(out,std::uint32_t(e.bytes.size()));p32(out,std::uint32_t(e.bytes.size()));p16(out,unsigned(e.path.size()));p16(out,0);out+=e.path;out+=e.bytes;
  sig(directory,1,2);p16(directory,20);p16(directory,20);p16(directory,0x0800);p16(directory,0);p16(directory,0);p16(directory,0x21);p32(directory,crc);p32(directory,std::uint32_t(e.bytes.size()));p32(directory,std::uint32_t(e.bytes.size()));p16(directory,unsigned(e.path.size()));p16(directory,0);p16(directory,0);p16(directory,0);p16(directory,0);p32(directory,0);p32(directory,offset);directory+=e.path;}
 const std::uint32_t at=std::uint32_t(out.size());out+=directory;sig(out,5,6);p16(out,0);p16(out,0);p16(out,unsigned(entries.size()));p16(out,unsigned(entries.size()));p32(out,std::uint32_t(directory.size()));p32(out,at);p16(out,0);return out;}
}
