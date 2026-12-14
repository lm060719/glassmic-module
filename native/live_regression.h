#pragma once
#include "live_input.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
inline void liveRegression() {
    const auto check=[](bool ok,const char* name){if(!ok){fprintf(stderr,"FAIL live: %s\n",name);std::abort();}};
    gm::LiveInput input;std::array<uint8_t,1920> bytes;std::array<float,960> out;
    for(size_t i=0;i<bytes.size();i+=2){bytes[i]=0x00;bytes[i+1]=0x40;}
    input.push(bytes.data(),1);input.push(bytes.data()+1,bytes.size()-1);input.read(out.data(),480);
    check(out[0]==0.5f&&out[479]==0.5f&&input.buffered()==480,"fragmented PCM16 frames and 20ms priming");
    input.read(out.data(),480);input.read(out.data(),480);
    check(out[0]==0&&input.missing==480,"underflow emits silence");
    input.push(bytes.data(),960);input.read(out.data(),480);
    check(out[0]==0&&input.buffered()==480,"underflow re-primes instead of stuttering");
    input.push(bytes.data(),960);input.read(out.data(),480);check(out[0]==0.5f,"re-prime resumes");
    input=gm::LiveInput{};
    input.push(bytes.data(),1);input.discard();input.push(bytes.data()+1,1919);input.read(out.data(),480);
    check(out[0]==0.5f&&out[479]==0.5f,"pause discard preserves split-sample alignment");
    input=gm::LiveInput{};
    for(int i=0;i<10;++i)input.push(bytes.data(),bytes.size());
    check(input.buffered()==4800&&input.dropped==4800,"bounded producer backlog");
    input.read(out.data(),480);
    check(input.buffered()==960&&input.dropped==8160,"high backlog returns to a short latency");
    input.discard();input.read(out.data(),480);check(out[0]==0,"pause cannot replay queued audio");
    for(size_t i=0;i<bytes.size();i+=2){bytes[i]=0x00;bytes[i+1]=0x80;}
    input.push(bytes.data(),bytes.size());input.read(out.data(),480);check(out[0]==-1.0f,"signed little-endian PCM");
    input=gm::LiveInput(true);
    for(size_t i=0;i<bytes.size();i+=4){bytes[i]=bytes[i+2]=0;bytes[i+1]=64;bytes[i+3]=192;}
    for(int i=0;i<2;++i)for(auto b:bytes)input.push(&b,1);
    input.read(out.data(),480);
    check(input.received==960&&out[0]==0.5f&&out[1]==-0.5f&&out[959]==-0.5f,"split stereo frames");
    puts("Live input regressions passed (fragmentation, priming, drift, pause, bounded backlog)");
}
