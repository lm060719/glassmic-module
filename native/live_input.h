#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>

namespace gm {
// Daemon-owned, bounded PCM16 LE mono/stereo 48 kHz jitter buffer. No callback IPC.
class LiveInput {
    std::array<std::array<float,2>,4800> data_{};
    size_t head_=0,size_=0;
    bool stereo_=false,haveLeft_=false;
    float left_=0;
    int carry_=-1;
    bool priming_=true;
public:
    explicit LiveInput(bool stereo=false):stereo_(stereo){}
    uint64_t received=0,dropped=0,missing=0;
    size_t buffered() const {return size_;}
    void discard() {head_=size_=0;priming_=true;} // keep split-sample byte alignment
    void push(const uint8_t* bytes,size_t count) {
        for(size_t i=0;i<count;++i) {
            if(carry_<0){carry_=bytes[i];continue;}
            const uint16_t bits=uint16_t(carry_)|(uint16_t(bytes[i])<<8);carry_=-1;
            const int value=bits<32768?int(bits):int(bits)-65536;
            const float sample=value/32768.0f;
            if(stereo_&&!haveLeft_){left_=sample;haveLeft_=true;continue;}
            if(size_==data_.size()){head_=(head_+1)%data_.size();--size_;++dropped;}
            data_[(head_+size_)%data_.size()]= {stereo_?left_:sample,sample};haveLeft_=false;++size_;++received;
        }
    }
    void read(float* out,size_t frames) {
        std::fill(out,out+2*frames,0.0f);
        // Keep latency bounded when producer/consumer clocks drift or scheduling stalls.
        if(size_>2880){size_t skip=size_-1440;head_=(head_+skip)%data_.size();size_-=skip;dropped+=skip;}
        if(priming_&&size_>=960)priming_=false;
        if(priming_){missing+=frames;return;}
        size_t copied=std::min(frames,size_);
        for(size_t i=0;i<copied;++i){
            const auto& frame=data_[(head_+i)%data_.size()];
            out[2*i]=frame[0];out[2*i+1]=frame[1];
        }
        head_=(head_+copied)%data_.size();size_-=copied;
        if(copied<frames){missing+=frames-copied;priming_=true;}
    }
};
}
