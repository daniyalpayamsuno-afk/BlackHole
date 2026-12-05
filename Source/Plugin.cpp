#include "Plugin.h"
BlackHole::AP::ParameterLayout BlackHole::parameters(){
    AP::ParameterLayout layout;
    const char* labels[]={"Gravity","Pull","Event Horizon","Mass","Time","Motion","Mix"};
    for(int i=0;i<7;i++){
        juce::NormalisableRange<float> range(i==4?.1f:0.f,i==1?24.f:i==4?12.f:100.f,i==4?.01f:.1f);
        if(i==4)range.setSkewForCentre(std::sqrt(.1f*12.f));
        auto attrs=juce::AudioParameterFloatAttributes().withLabel(i==1?"st":i==4?"s":"%");
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[i],1},labels[i],range,factory[0].values[i],attrs));
    }
    for(int i=7;i<9;i++)layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[i],1},i==7?"Freeze":"Bypass",false));
    return layout;
}
BlackHole::BlackHole()
    :AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
     state(*this,nullptr,"BlackHoleState",parameters()){
    for(int i=0;i<9;i++)raw[i]=state.getRawParameterValue(ids[i]);
    for(int i=0;i<2;++i)engines[i].prepare(48000.,i);
    setLatencySamples(Engine::latency);
}
void BlackHole::prepareToPlay(double rate,int){
    for(int i=0;i<2;++i)engines[i].prepare(rate,i);
    meter.store(0.f,std::memory_order_relaxed);
    setLatencySamples(Engine::latency);
}
void BlackHole::releaseResources(){reset();}
void BlackHole::reset(){
    for(auto& e:engines)e.reset();
    meter.store(0.f,std::memory_order_relaxed);
}
bool BlackHole::isBusesLayoutSupported(const BusesLayout& l)const{
    auto s=l.getMainOutputChannelSet();return s==l.getMainInputChannelSet()&&(s==juce::AudioChannelSet::mono()||s==juce::AudioChannelSet::stereo());
}
void BlackHole::run(juce::AudioBuffer<float>& b,bool forced){
    juce::ScopedNoDenormals guard;
    const int numSamples=b.getNumSamples();
    const int activeChannels=std::min({getTotalNumInputChannels(),getTotalNumOutputChannels(),b.getNumChannels(),int(engines.size())});
    for(int ch=activeChannels;ch<b.getNumChannels();++ch)b.clear(ch,0,numSamples);
    if(numSamples<=0)return;
    Controls p{
        raw[0]->load(std::memory_order_relaxed)*.01f,
        raw[1]->load(std::memory_order_relaxed),
        raw[2]->load(std::memory_order_relaxed)*.01f,
        raw[3]->load(std::memory_order_relaxed)*.01f,
        raw[4]->load(std::memory_order_relaxed),
        raw[5]->load(std::memory_order_relaxed)*.01f,
        raw[6]->load(std::memory_order_relaxed)*.01f,
        raw[7]->load(std::memory_order_relaxed)>.5f
    };
    const bool bypass=forced||raw[8]->load(std::memory_order_relaxed)>.5f;
    float peak=0;
    for(int ch=0;ch<activeChannels;ch++){
        auto* samples=b.getWritePointer(ch);auto& e=engines[ch];
        for(int i=0;i<numSamples;++i)samples[i]=e.process(samples[i],p,bypass);
        peak=std::max(peak,e.energy());
    }
    meter.store(peak,std::memory_order_relaxed);
}
void BlackHole::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,false);}
void BlackHole::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,true);}
void BlackHole::setCurrentProgram(int i){
    if(!juce::isPositiveAndBelow(i,50))return;
    program.store(i,std::memory_order_relaxed);
    for(int k=0;k<8;++k){
        if(auto* p=state.getParameter(ids[k])){
            p->beginChangeGesture();
            p->setValueNotifyingHost(k==7?0.f:p->convertTo0to1(factory[i].values[k]));
            p->endChangeGesture();
        }
    }
    updateHostDisplay(ChangeDetails{}.withProgramChanged(true));
}
void BlackHole::getStateInformation(juce::MemoryBlock& data){
    auto v=state.copyState();
    v.setProperty("program",program.load(std::memory_order_relaxed),nullptr);
    if(auto x=v.createXml())copyXmlToBinary(*x,data);
}
void BlackHole::setStateInformation(const void* ptr,int len){
    if(ptr==nullptr||len<=0)return;
    if(auto x=getXmlFromBinary(ptr,len)){
        auto v=juce::ValueTree::fromXml(*x);
        if(v.hasType("BlackHoleState")){
            program.store(juce::jlimit(0,49,int(v.getProperty("program",0))),std::memory_order_relaxed);
            state.replaceState(v);
            updateHostDisplay(ChangeDetails{}.withProgramChanged(true).withNonParameterStateChanged(true));
        }
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new BlackHole;}
