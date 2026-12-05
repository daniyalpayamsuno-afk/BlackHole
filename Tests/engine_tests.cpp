#include "Engine.h"
#include "Presets.h"
#include <iostream>
#include <limits>
#include <memory>
#include <set>
#include <string>

int main(){
    std::set<std::string> names;
    for(const auto& preset:factory)names.insert(preset.name);
    if(names.size()!=50)return 1;

    // Default-constructed Engine must be safe to run immediately without prepare()
    {
        auto rawDsp=std::make_unique<Engine>();
        Controls p;
        for(int i=0;i<4096;++i){
            float out=rawDsp->process(.25f*std::sin(.1f*float(i)),p,false);
            if(!std::isfinite(out)||!std::isfinite(rawDsp->energy()))return 6;
        }
    }

    auto dsp=std::make_unique<Engine>();
    for(auto rate:{11025,22050,44100,48000,88200,96000,192000}){
        // Zero-gravity latency-matched dry neutrality
        dsp->prepare(rate,0);Controls p;p.gravity=0;
        for(int i=0;i<8192;i++){
            float out=dsp->process(i==0?1.f:0.f,p,false);
            if(std::abs(out-(i==Engine::latency?1.f:0.f))>1.e-6f)return 2;
        }

        // Initial bypass=true must pass dry impulse cleanly with zero wet leakage
        dsp->prepare(rate,1);p.gravity=1.f;p.mix=1.f;p.mass=1.f;
        for(int i=0;i<8192;i++){
            float out=dsp->process(i==0?1.f:0.f,p,true);
            if(std::abs(out-(i==Engine::latency?1.f:0.f))>1.e-6f)return 7;
        }

        // Extreme settings + freeze + NaN input + bypass transition
        dsp->prepare(rate,0);
        p.gravity=p.mass=p.horizon=p.motion=p.mix=1;p.pull=24;p.time=12;
        float maximum=0;
        for(int i=0;i<rate*2;i++){
            p.freeze=i>rate/2 && i<rate;
            float x=i<rate/2?.7f*std::sin(i*(440.f*6.2831853f/rate)):0.f;
            if(i==rate+100)x=std::numeric_limits<float>::quiet_NaN();
            float out=dsp->process(x,p,i>rate*3/2);
            if(!std::isfinite(out)||std::abs(out)>8)return 3;
            maximum=std::max(maximum,std::abs(out));
        }
        if(maximum<.0001f)return 4;

        // reset() must completely silence ringing delay lines and frozen spectra
        dsp->reset();
        p.freeze=false;
        for(int i=0;i<4096;++i){
            float out=dsp->process(0.f,p,false);
            if(std::abs(out)>1.e-7f)return 8;
        }
        if(dsp->energy()>1.e-7f)return 9;
    }

    // Out-of-bounds / NaN parameter resilience
    {
        dsp->prepare(48000,0);
        const float nan=std::numeric_limits<float>::quiet_NaN();
        Controls bad{-1.f,-12.f,2.5f,nan,-5.f,10.f,-.5f,true};
        for(int i=0;i<8192;++i){
            float out=dsp->process(.5f*std::sin(.05f*float(i)),bad,false);
            if(!std::isfinite(out)||std::abs(out)>8.f)return 10;
        }
    }

    dsp->prepare(48000,0);Controls p;p.gravity=1;p.mass=0;p.pull=12;p.horizon=0;p.mix=1;
    float previous=0;int crossings=0;
    for(int i=0;i<96000;++i){
        float out=dsp->process(.4f*std::sin(6.283185307f*440.f*i/48000.f),p,false);
        if(i>=48000 && previous<=0 && out>0)++crossings;
        previous=out;
    }
    std::cout<<"Octave-down frequency: "<<crossings<<" Hz\n";
    return std::abs(crossings-220)>4?5:0;
}
