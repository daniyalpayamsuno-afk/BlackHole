#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>

// Single-channel streaming phase vocoder with four-line orthogonal feedback.
struct Controls { float gravity=.35f,pull=7,horizon=.4f,mass=.3f,time=2.5f,motion=.2f,mix=.5f; bool freeze=false; };
class Engine {
    static constexpr int N=2048,H=512,K=N/2;
    static constexpr float pi=3.14159265358979323846f;
    using C=std::complex<float>;
    std::array<float,N> window{},input{},overlap{};
    std::array<int,N> permutation{};
    std::array<C,K> twiddle{};
    std::array<C,N> bins{},out{};
    std::array<float,K+1> oldPhase{},phase{},magnitude{},frequency{},diffused{};
    std::array<float,K+1> capturedPhase{};
    std::array<int,K+1> peaks{};
    std::array<std::vector<float>,4> delay;
    std::array<size_t,4> read{};
    std::array<float,4> damp{},feedback{};
    int cursor=0,hop=0; bool held=false,first=true,primed=false;
    double rate=48000; float side=1,lfo=0,bloom=0,neutral=0,blend=.5f,power=0,bypassMix=0;
    static float clean(float v,float lo,float hi,float fallback){
        return std::isfinite(v)?std::clamp(v,lo,hi):fallback;
    }
    static Controls sanitize(const Controls& p){
        return {
            clean(p.gravity,0.f,1.f,.35f),
            clean(p.pull,0.f,24.f,7.f),
            clean(p.horizon,0.f,1.f,.4f),
            clean(p.mass,0.f,1.f,.3f),
            clean(p.time,.1f,12.f,2.5f),
            clean(p.motion,0.f,1.f,.2f),
            clean(p.mix,0.f,1.f,.5f),
            p.freeze
        };
    }
    void fft(std::array<C,N>& data,bool inverse) {
        for(int i=0;i<N;++i) if(i<permutation[i]) std::swap(data[i],data[permutation[i]]);
        for(int n=2;n<=N;n*=2) for(int j=0;j<n/2;++j) {
            C w=twiddle[j*N/n]; if(inverse) w=std::conj(w);
            for(int i=j;i<N;i+=n) {auto a=data[i],b=w*data[i+n/2];data[i]=a+b;data[i+n/2]=a-b;}
        }
        if(inverse) for(auto& x:data)x/=float(N);
    }
    void frame(const Controls& p) {
        for(int i=0;i<N;++i) bins[i]={input[(cursor+i)%N]*window[i],0};
        fft(bins,false);out.fill({});
        float g=p.gravity,ratio=std::exp2(-p.pull*std::pow(g,1.2f)/12.f);
        float memory=.78f*g*(.3f+.7f*p.mass);
        float cutoff=std::max(1.f,std::min(float(rate)*.46f,18000.f)*std::exp2(-5.4f*g*p.horizon));
        for(int k=0;k<=K;++k){
            float phi=std::arg(bins[k]),omega=2*pi*k/N;
            float deviation=std::remainder(phi-oldPhase[k]-H*omega,2*pi);
            oldPhase[k]=phi;
            float previousMagnitude=magnitude[k];
            if(!held || !p.freeze){
                magnitude[k]=memory*magnitude[k]+(1-memory)*std::abs(bins[k]);
                frequency[k]=first?omega:omega+deviation/H;
                capturedPhase[k]=phi;
            }
            if(first || (previousMagnitude<1.e-5f && magnitude[k]>1.e-4f))phase[k]=phi;
            else phase[k]=std::remainder(phase[k]+H*frequency[k]*ratio,2*pi);
        }
        int peakCount=0;
        for(int k=1;k<K;++k)
            if(magnitude[k]>1.e-6f && magnitude[k]>=magnitude[k-1] && magnitude[k]>magnitude[k+1])
                peaks[peakCount++]=k;
        int peakIndex=0;
        for(int k=1;k<K;++k){
            float hz=k*float(rate)/N;
            float spread=.23f*g*(.3f+.7f*p.mass)*std::min(1.f,hz/200.f);
            diffused[k]=(1-2*spread)*magnitude[k]+spread*(magnitude[k-1]+magnitude[k+1]);
            float x=hz*ratio/cutoff;
            float boundary=1.f/std::sqrt(1.f+x*x*x*x);
            boundary*=1.f+.42f*g*p.horizon*std::exp(-8.f*(x-1)*(x-1));
            float dest=std::clamp(k*ratio,0.f,float(K));
            int j=int(dest);float frac=dest-float(j);
            while(peakIndex+1<peakCount && 2*k>peaks[peakIndex]+peaks[peakIndex+1])++peakIndex;
            int peak=peakCount?peaks[peakIndex]:k;
            float locked=std::abs(k-peak)<=3?phase[peak]+capturedPhase[k]-capturedPhase[peak]:phase[k];
            C z=std::polar(diffused[k]*boundary,locked);
            if(j>0 && j<K)out[j]+=z*(1-frac);
            if(j+1>0 && j+1<K)out[j+1]+=z*frac;
        }
        for(int k=1;k<K;++k)out[N-k]=std::conj(out[k]);
        fft(out,true);
        for(int i=0;i<N;++i)overlap[(cursor+i)%N]+=out[i].real()*window[i]*(2.f/3);
        held=p.freeze;first=false;
        for(int i=0;i<4;i++)feedback[i]=std::min(.999f,float(std::pow(.001,double(delay[i].size())/(rate*p.time))));
    }
public:
    static constexpr int latency=N;
    Engine(){prepare(48000.,0);}
    void reset() noexcept {
        input.fill(0.f);overlap.fill(0.f);bins.fill({});out.fill({});
        oldPhase.fill(0.f);phase.fill(0.f);magnitude.fill(0.f);frequency.fill(0.f);
        diffused.fill(0.f);capturedPhase.fill(0.f);peaks.fill(0);
        for(auto& line:delay)std::fill(line.begin(),line.end(),0.f);
        read.fill(0);damp.fill(0.f);feedback.fill(0.f);
        cursor=0;hop=0;held=false;first=true;primed=false;
        lfo=0.f;bloom=0.f;neutral=0.f;blend=.5f;power=0.f;bypassMix=0.f;
    }
    void prepare(double sr,int ch) {
        rate=std::isfinite(sr)&&sr>1000.?sr:48000.;
        side=ch?-1.f:1.f;
        for(int i=0;i<N;++i){
            window[i]=.5f-.5f*std::cos(2*pi*i/N);
            int perm=0,k=i;for(int b=0;b<11;++b){perm=(perm<<1)|(k&1);k>>=1;}
            permutation[i]=perm;
        }
        for(int i=0;i<K;++i)twiddle[i]=std::polar(1.f,-2*pi*i/N);
        const double seconds[]={.0297,.0371,.0411,.0533};
        for(int i=0;i<4;++i)delay[i].assign(std::max(2,int(rate*seconds[i])),0.f);
        reset();
    }
    float energy()const noexcept{return std::sqrt(std::max(0.f,power));}
    float process(float sample,const Controls& rawControls,bool bypass) {
        if(!std::isfinite(sample))sample=0;
        const Controls p=sanitize(rawControls);
        const float target=p.freeze?1.f:std::min(1.f,p.gravity*12.f);
        if(!primed){
            primed=true;
            bloom=p.mass;
            neutral=target;
            blend=p.mix;
            bypassMix=float(bypass);
        }
        const float stepScale=std::clamp(float(48000./rate),.1f,4.f);
        float dry=input[cursor],wet=overlap[cursor];overlap[cursor]=0;
        input[cursor]=std::clamp(sample,-32.f,32.f);
        cursor=(cursor+1)%N;if(++hop==H){hop=0;frame(p);}
        float sum=0;
        for(int i=0;i<4;++i){auto tap=delay[i][read[i]];damp[i]+=(.92f-.57f*p.horizon*p.gravity)*(tap-damp[i]);sum+=damp[i];}
        for(int i=0;i<4;++i){delay[i][read[i]]=std::tanh(wet*(.1f+.4f*p.mass)*p.gravity+feedback[i]*(damp[i]-.5f*sum));read[i]=(read[i]+1)%delay[i].size();}
        lfo+=float((2*pi*.17)/rate);if(lfo>2*pi)lfo-=2*pi;
        bloom+=std::min(1.f,.002f*stepScale)*(p.mass-bloom);
        wet+=.45f*sum*bloom*(1+.15f*side*std::sin(lfo)*p.motion);
        neutral+=std::min(1.f,.004f*stepScale)*(target-neutral);wet=dry+neutral*(wet-dry);
        if(!std::isfinite(wet))wet=0;
        power+=std::min(1.f,.001f*stepScale)*(wet*wet-power);
        blend+=std::min(1.f,.003f*stepScale)*(p.mix-blend);
        bypassMix+=std::min(1.f,.005f*stepScale)*(float(bypass)-bypassMix);
        return dry+(wet-dry)*blend*(1-bypassMix);
    }
};
