#pragma once
#include "reader.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

// The same production Reader runs in the Windows harness and Android selftest.
inline void readerRegression() {
    using namespace gm;
    const auto check=[](bool ok,const char* label) {
        if(!ok){fprintf(stderr,"FAIL mixing: %s\n",label);std::abort();}
    };
    SharedAudio audio;ClientStats stats;
    const auto reset=[&](float value) {
        audio.mode.store(uint32_t(Mode::File));audio.mixEnabled.store(1);audio.micLevel.store(100);
        audio.heartbeatNs.store(nowNs());audio.floorFrame.store(0);audio.writeFrame.store(4000);
        audio.generation.fetch_add(1);stats.allowed.store(1);
        for(int i=0;i<4000;++i)sampleStore(&audio,i,value);
    };
    for(int rate:{8000,16000,44100,48000,96000,192000})for(int channels:{1,2,8}) {
        reset(0.25f);Reader f,i;
        std::array<float,64*8> floats{};std::array<int16_t,64*8> ints{};
        for(int n=0;n<64*channels;++n){floats[n]=(n%2)?-0.125f:0.25f;ints[n]=(n%2)?-4096:8192;}
        check(f.fill(&audio,&stats,floats.data(),true,channels,rate,64),"float capture");
        check(i.fill(&audio,&stats,ints.data(),false,channels,rate,64),"PCM16 capture");
        for(int n=0;n<64*channels;++n) {
            const float expected=(n%2)?0.125f:0.5f;
            check(fabsf(floats[n]-expected)<0.0001f,"independent microphone channels and resampling");
            check(abs(int(ints[n])-int(lrintf(expected*32767)))<=1,"PCM16 normalization");
        }
    }
    for(int rate:{16000,44100,48000,96000}) {
        reset(0);audio.mixEnabled.store(0);
        for(int i=0;i<4000;++i)sampleStore(&audio,i,0.5f,-0.25f);
        Reader stereo,mono;float pair[2]{},average=0;
        check(stereo.fill(&audio,&stats,pair,true,2,rate,1)&&fabsf(pair[0]-0.5f)<1e-4f&&fabsf(pair[1]+0.25f)<1e-4f,"independent stereo");
        check(mono.fill(&audio,&stats,&average,true,1,rate,1)&&fabsf(average-0.125f)<1e-4f,"stereo downmix");
    }
    reset(0.25f);Reader reader;std::array<float,64> pcm{};
    pcm.fill(0.125f);audio.micLevel.store(200);
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(fabsf(pcm[0]-0.5f)<0.0001f,"microphone boost");
    pcm.fill(0.5f);audio.micLevel.store(0);
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(pcm[0]==0.25f,"microphone mute leaves accompaniment");
    pcm.fill(0.5f);audio.mixEnabled.store(0);audio.micLevel.store(100);
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(pcm[0]==0.25f,"replacement mode unchanged");
    reset(0.0f);pcm.fill(0.375f);
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(pcm[0]==0.375f,"paused/empty accompaniment keeps voice");
    audio.floorFrame.store(4000);audio.generation.fetch_add(1);pcm.fill(-0.375f);
    const auto missing=stats.missing.load();
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(pcm[0]==-0.375f&&stats.missing.load()==missing+64,"underrun keeps voice and accounts missing frames");
    audio.mode.store(uint32_t(Mode::Silence));pcm.fill(std::numeric_limits<float>::quiet_NaN());
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(pcm[0]==0&&pcm[63]==0,"silence mutes both sources");
    for(int gate=0;gate<3;++gate) {
        reset(0.25f);pcm.fill(0.375f);
        if(gate==0)audio.mode.store(uint32_t(Mode::Real));
        if(gate==1)stats.allowed.store(0);
        if(gate==2)audio.heartbeatNs.store(nowNs()-600000000);
        check(!reader.fill(&audio,&stats,pcm.data(),true,1,48000,64)&&pcm[0]==0.375f,"real, revoked target and stale daemon bypass mixing");
    }
    for(float sign:{-1.0f,1.0f}) {
        reset(sign);audio.micLevel.store(200);pcm.fill(sign);
        reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
        check(std::isfinite(pcm[0])&&pcm[0]*sign>=0.89f&&fabsf(pcm[0])<=1,"overload bounded without polarity wrap");
        std::array<int16_t,64> ints;ints.fill(sign>0?32767:-32768);
        Reader integer;integer.fill(&audio,&stats,ints.data(),false,1,48000,64);
        check(ints[0]*sign>29000,"integer overload never wraps");
    }
    reset(0.25f);pcm.fill(std::numeric_limits<float>::infinity());
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(pcm[0]==0.25f,"non-finite microphone input sanitized");
    reset(std::numeric_limits<float>::quiet_NaN());pcm.fill(0.25f);
    reader.fill(&audio,&stats,pcm.data(),true,1,48000,64);
    check(pcm[0]==0.25f,"non-finite virtual input sanitized");
    puts("Reader mixing regressions passed (six rates, mono/stereo/eight channels, float/PCM16)");
}
