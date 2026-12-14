#pragma once
#include "audio_buffer.h"
#include <array>
#include <cmath>
namespace gm {
class Reader {
    uint32_t generation_=0;int rate_=0;
    double cursor_=0;
    uint64_t lastRead_=0;
    std::array<std::array<float,17>,64> filter_{};
    void configure(int rate) {
        rate_=rate;
        if(rate>=int(RATE))return;
        constexpr double pi=3.14159265358979323846;
        double cutoff=0.45*rate/RATE;
        for(int phase=0;phase<64;++phase) {
            double sum=0;
            for(int t=0;t<17;++t) {
                double x=t-8-double(phase)/64;
                double sinc=fabs(x)<1e-9?2*cutoff:sin(2*pi*cutoff*x)/(pi*x);
                double window=0.42-0.5*cos(2*pi*t/16)+0.08*cos(4*pi*t/16);
                filter_[phase][t]=float(sinc*window);sum+=filter_[phase][t];
            }
            for(auto& v:filter_[phase])v=float(v/sum);
        }
    }
public:
    bool fill(const SharedAudio* s,ClientStats* stats,void* out,bool floating,int channels,int rate,int frames) {
        if(!s||!stats||!out||channels<1||channels>8||rate<8000||rate>192000||frames<=0||frames>65536)return false;
        uint64_t now=nowNs();stats->captureNs.store(now,std::memory_order_relaxed);
        uint64_t heartbeat=s->heartbeatNs.load(std::memory_order_acquire);
        uint32_t mode=s->mode.load(std::memory_order_acquire);
        if(!stats->allowed.load()||mode==uint32_t(Mode::Real)||!heartbeat||heartbeat>now||now-heartbeat>500000000)return false;
        const bool mix = mode==uint32_t(Mode::File) && s->mixEnabled.load(std::memory_order_acquire)!=0;
        const float micGain = std::min(s->micLevel.load(std::memory_order_relaxed),200u)/100.0f;
        uint64_t write=s->writeFrame.load(std::memory_order_acquire),floor=s->floorFrame.load(std::memory_order_acquire);
        uint32_t generation=s->generation.load(std::memory_order_acquire);
        if(generation!=generation_||now-lastRead_>250000000||rate_!=rate) {
            generation_=generation;cursor_=double(std::max(floor,write> CUSHION?write-CUSHION:0));
            if(rate_!=rate)configure(rate);
        }
        lastRead_=now;
        uint64_t oldest=std::max(floor,write>CAPACITY?write-CAPACITY:0);
        if(cursor_<oldest){stats->skipped.fetch_add(oldest-uint64_t(cursor_));cursor_=double(std::max(oldest,write>CUSHION?write-CUSHION:0));}
        uint64_t missing=0;
        double step=double(RATE)/rate;
        for(int f=0;f<frames;++f) {
            StereoFrame frame{};
            uint64_t index=uint64_t(cursor_);
            if(mode==uint32_t(Mode::File)) {
                int future=rate<int(RATE)?8:1;
                if(index+future<write) {
                    double fraction=cursor_-index;
                    if(rate<int(RATE)) {
                        const auto& filter=filter_[std::min(63,int(fraction*64))];
                        for(int tap=0;tap<17;++tap) {
                            int64_t position=int64_t(index)+tap-8;
                            position=std::max<int64_t>(int64_t(oldest),position);
                            const auto sample=sampleLoad(s,uint64_t(position));
                            frame.left+=sample.left*filter[tap];
                            frame.right+=sample.right*filter[tap];
                        }
                    } else {
                        auto a=sampleLoad(s,index),b=sampleLoad(s,index+1);
                        frame.left=a.left+float(fraction)*(b.left-a.left);
                        frame.right=a.right+float(fraction)*(b.right-a.right);
                    }
                    cursor_+=step;
                } else ++missing;
            }
            const float mono=(frame.left+frame.right)*0.5f;
            for(int c=0;c<channels;++c) {
                const int index=f*channels+c;
                const float value=channels==1||c>=2?mono:(c==0?frame.left:frame.right);
                float result=std::isfinite(value)?std::clamp(value,-1.0f,1.0f):0.0f;
                if(mix) {
                    float mic=floating?static_cast<float*>(out)[index]:static_cast<int16_t*>(out)[index]/32768.0f;
                    if(!std::isfinite(mic))mic=0;
                    result+=std::clamp(mic,-1.0f,1.0f)*micGain;
                    // Transparent below the knee; bounded even for two full-scale sources.
                    const float magnitude=fabsf(result);
                    if(magnitude>0.89f)result=copysignf(0.89f+0.11f*tanhf((magnitude-0.89f)/0.11f),result);
                }
                if(floating)static_cast<float*>(out)[index]=result;
                else static_cast<int16_t*>(out)[index]=int16_t(lrintf(result*32767));
            }
        }
        stats->reads.fetch_add(1,std::memory_order_relaxed);
        stats->frames.fetch_add(uint64_t(frames),std::memory_order_relaxed);
        stats->missing.fetch_add(missing,std::memory_order_relaxed);
        return true;
    }
};
// Fixed readers keyed by stream. Audio callbacks must not use thread_local:
// Android's emulated TLS mallocs and locks on a thread's first access.
template<size_t N> class ReaderPool {
    struct Slot {
        std::atomic<const void*> key{nullptr};
        std::atomic<uint64_t> touched{0};
        std::atomic_flag busy=ATOMIC_FLAG_INIT; // try-lock only; never waited on
        Reader reader;
    };
    std::array<Slot,N> slots_{};
    static bool wanted(const Slot& s,int pass,const void* stream,uint64_t now) {
        const void* key=s.key.load(std::memory_order_relaxed);
        if(pass==0)return key==stream;
        if(pass==1)return key==nullptr;
        uint64_t touched=s.touched.load(std::memory_order_relaxed);
        return touched<=now&&now-touched>250000000;
    }
public:
    bool fill(const void* stream,const SharedAudio* s,ClientStats* stats,void* out,bool floating,int channels,int rate,int frames) {
        const uint64_t now=nowNs();
        Slot* found=nullptr;
        // This stream's reader, then a free slot, then one idle for 250 ms.
        for(int pass=0;pass<3&&!found;++pass)
            for(auto& slot:slots_) {
                if(!wanted(slot,pass,stream,now)||slot.busy.test_and_set(std::memory_order_acquire))continue;
                if(wanted(slot,pass,stream,now)){found=&slot;break;}
                slot.busy.clear(std::memory_order_release);
            }
        // A large number of streams falls back to the real microphone.
        if(!found)return false;
        if(found->key.load(std::memory_order_relaxed)!=stream){found->reader=Reader{};found->key.store(stream,std::memory_order_relaxed);}
        found->touched.store(now,std::memory_order_relaxed);
        bool filled=found->reader.fill(s,stats,out,floating,channels,rate,frames);
        found->busy.clear(std::memory_order_release);
        return filled;
    }
};
}
