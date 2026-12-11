#include "MotionCore.h"
#include <iostream>
#include <fstream>
#include <set>
using namespace motion;
void check(bool b){if(!b)throw std::runtime_error("test failed");}
int main(int argc,char**argv){std::set<std::vector<uint8_t>> files;for(int e=0;e<engineCount;e++){Settings s;s.engine=e;auto p=generate(s);check(p.front().tick==0&&p.back().tick==duration(s));for(auto x:p)check(std::isfinite(x.value)&&x.value>=0&&x.value<=1);auto m=midi(s,p);check(m.size()>30&&m[0]=='M'&&m[13]==192);files.insert(m);check(m==midi(s,generate(s)));}check(files.size()==engineCount);Settings s;auto p=generate(s);check(p.front().value==0&&p.back().value==1);paint(p,0,.25,960,.75);check(p[0].value==.25&&p[48].value==.75);auto m=midi(s,generate(s));if(argc>1){std::ofstream f(argv[1],std::ios::binary);f.write(reinterpret_cast<char*>(m.data()),m.size());}s.bars=128;s.beats=12;s.resolution=96;auto big=generate(s);check(big.size()==147457);check(!midi(s,big).empty());std::cout<<"16 distinct deterministic engines, bounds, paint, maximum length and MIDI header passed\n";}
