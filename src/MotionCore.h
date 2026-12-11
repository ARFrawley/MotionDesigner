#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>
namespace motion {
constexpr int ppq=960;
constexpr double pi=3.14159265358979323846;
inline constexpr const char* names[]={"Exponential rise","Exponential fall","Sidechain pump","Sine LFO","Triangle LFO","Trance gate","Accelerating LFO","Rhythmic staircase","Organic drift","Pitch scoop","Evolving vibrato","Stereo swing","Delay throws","Tension and release","Polyrhythm","Morphing LFO"};
constexpr int engineCount=sizeof(names)/sizeof(names[0]);
struct Settings { int engine=0,bars=8,beats=4,rate=8,depth=100,tension=50,variation=0,seed=1,cc=1,channel=1,bpm=128,resolution=48; bool invert=false; };
inline Settings clean(Settings s){s.engine=std::clamp(s.engine,0,engineCount-1);s.bars=std::clamp(s.bars,1,128);s.beats=std::clamp(s.beats,1,12);s.rate=std::clamp(s.rate,1,128);s.depth=std::clamp(s.depth,0,100);s.tension=std::clamp(s.tension,0,100);s.variation=std::clamp(s.variation,0,100);s.cc=std::clamp(s.cc,0,119);s.channel=std::clamp(s.channel,1,16);s.bpm=std::clamp(s.bpm,30,300);s.resolution=std::clamp(s.resolution,1,96);return s;}
inline double unit(double x){return std::clamp(x,0.0,1.0);}
inline double frac(double x){return x-std::floor(x);}
inline double raw(const Settings& s,double t){double c=t*s.rate,f=frac(c),q=.35+s.tension/25.0,phase=static_cast<double>(static_cast<uint32_t>(s.seed)%10007)*.017; double y=0;
 switch(s.engine){
 case 0:y=std::pow(t,q);break;
 case 1:y=1-std::pow(t,q);break;
 case 2:y=1-std::pow(1-f,q);break;
 case 3:y=.5-.5*std::cos(2*pi*c);break;
 case 4:y=1-std::abs(2*f-1);break;
 case 5:y=f<(.15+.7*s.tension/100.0)?1:0;break;
 case 6:y=.5-.5*std::cos(2*pi*s.rate*std::pow(t,1.1+s.tension/50.0));break;
 case 7:y=std::min(1.0,std::floor(c)/std::max(1,s.rate-1));break;
 case 8:y=.5+.22*std::sin(c*2.31+phase)+.13*std::sin(c*5.17+phase*2)+.08*std::sin(c*11.1+phase*.3);break;
 case 9:y=.5-.45*std::pow(1-f,3)*std::sin(pi*std::min(1.0,f*8));break;
 case 10:y=.5+.45*std::pow(t,.5)*std::sin(2*pi*c);break;
 case 11:y=.5+.44*std::sin(2*pi*c+.35*std::sin(2*pi*t));break;
 case 12:y=(f>.70&&f<.86)?std::sin(pi*(f-.70)/.16):0;break;
 case 13:y=t<.85?std::pow(t/.85,q):std::pow((1-t)/.15,.65);break;
 case 14:y=.5+.25*std::sin(2*pi*c)+.25*std::sin(2*pi*c*1.5);break;
 case 15:y=(1-t)*(.5-.5*std::cos(2*pi*c))+t*(1-std::abs(2*f-1));break;
 }
 y=unit(y+s.variation/100.0*(.12*std::sin(t*37+phase)+.06*std::sin(t*91+phase*2))*std::sin(pi*t));if(s.invert)y=1-y;return unit(y*s.depth/100.0);}
struct Point{int tick;double value;};
inline int duration(const Settings& s){return s.bars*s.beats*ppq;}
inline std::vector<Point> generate(Settings settings){auto s=clean(settings);int end=duration(s), step=ppq/s.resolution;std::vector<Point> out;out.reserve(end/step+2);for(int tick=0;tick<end;tick+=step)out.push_back({tick,raw(s,double(tick)/end)});out.push_back({end,raw(s,1)});return out;}
inline void paint(std::vector<Point>& p,int a,double av,int b,double bv){if(p.empty())return;if(a>b){std::swap(a,b);std::swap(av,bv);}a=std::clamp(a,0,p.back().tick);b=std::clamp(b,0,p.back().tick);auto it=std::lower_bound(p.begin(),p.end(),a,[](const Point& x,int t){return x.tick<t;});if(it!=p.begin()&&(it==p.end()||it->tick>a))--it;for(;it!=p.end();++it){auto t=it->tick;it->value=unit(a==b?bv:av+(bv-av)*unit(double(t-a)/(b-a)));if(t>=b)break;}}
inline void be(std::vector<uint8_t>& o,uint32_t v,int n){for(int i=n-1;i>=0;--i)o.push_back(uint8_t(v>>(8*i)));}
inline void vlq(std::vector<uint8_t>& o,uint32_t v){uint8_t x[5];int n=0;x[n++]=v&127;while((v>>=7))x[n++]=uint8_t((v&127)|128);while(n)o.push_back(x[--n]);}
inline std::vector<uint8_t> midi(Settings settings,const std::vector<Point>& p){auto s=clean(settings);if(p.empty()||p.front().tick!=0||p.back().tick!=duration(s))throw std::invalid_argument("curve length");std::vector<uint8_t> tr;auto meta=[&](int type,std::initializer_list<uint8_t> bytes){tr.push_back(0);tr.push_back(255);tr.push_back(uint8_t(type));tr.push_back(uint8_t(bytes.size()));tr.insert(tr.end(),bytes);};int tempo=60000000/s.bpm;meta(0x51,{uint8_t(tempo>>16),uint8_t(tempo>>8),uint8_t(tempo)});meta(0x58,{uint8_t(s.beats),2,24,8});int lastTick=0,lastValue=-1,prev=-1;for(auto x:p){if(x.tick<=prev||!std::isfinite(x.value))throw std::invalid_argument("invalid point");prev=x.tick;int v=int(std::lround(unit(x.value)*127));if(v==lastValue&&x.tick!=p.back().tick)continue;vlq(tr,x.tick-lastTick);tr.push_back(uint8_t(0xb0+s.channel-1));tr.push_back(uint8_t(s.cc));tr.push_back(uint8_t(v));lastTick=x.tick;lastValue=v;}vlq(tr,duration(s)-lastTick);tr.insert(tr.end(),{255,47,0});std::vector<uint8_t> o={'M','T','h','d',0,0,0,6,0,0,0,1};be(o,ppq,2);o.insert(o.end(),{'M','T','r','k'});be(o,uint32_t(tr.size()),4);o.insert(o.end(),tr.begin(),tr.end());return o;}
}
