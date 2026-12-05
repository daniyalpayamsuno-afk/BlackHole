#include "Plugin.h"
BlackHole::AP::ParameterLayout BlackHole::parameters(){
    AP::ParameterLayout layout;
    const char* labels[]={"Gravity","Pull","Event Horizon","Mass","Time","Motion","Mix"};
    for(int i=0;i<7;i++){
        juce::NormalisableRange<float> range(i==4?.1f:0.f,i==1?24.f:i==4?12.f:100.f,i==4?.01f:.1f);
        if(i==4)range.setSkewForCentre(std::sqrt(.1f*12.f));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[i],1},labels[i],range,factory[0].values[i]));
    }
    for(int i=7;i<9;i++)layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[i],1},i==7?"Freeze":"Bypass",false));
    return layout;
}
BlackHole::BlackHole():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"BlackHoleState",parameters()){
    for(int i=0;i<9;i++)raw[i]=state.getRawParameterValue(ids[i]);
}
void BlackHole::prepareToPlay(double rate,int){for(int i=0;i<2;++i)engines[i].prepare(rate,i);setLatencySamples(Engine::latency);}
bool BlackHole::isBusesLayoutSupported(const BusesLayout& l)const{
    auto s=l.getMainOutputChannelSet();return s==l.getMainInputChannelSet()&&(s==juce::AudioChannelSet::mono()||s==juce::AudioChannelSet::stereo());
}
void BlackHole::run(juce::AudioBuffer<float>& b,bool forced){
    juce::ScopedNoDenormals guard;
    Controls p{raw[0]->load()*.01f,raw[1]->load(),raw[2]->load()*.01f,raw[3]->load()*.01f,raw[4]->load(),raw[5]->load()*.01f,raw[6]->load()*.01f,raw[7]->load()>.5f};
    const bool bypass=forced||raw[8]->load()>.5f;
    float peak=0;for(int ch=0;ch<b.getNumChannels();ch++){
        auto* samples=b.getWritePointer(ch);auto& e=engines[ch];
        for(int i=0;i<b.getNumSamples();++i)samples[i]=e.process(samples[i],p,bypass);
        peak=std::max(peak,e.energy());
    }meter.store(peak,std::memory_order_relaxed);
}
void BlackHole::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,false);}
void BlackHole::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,true);}
void BlackHole::setCurrentProgram(int i){
    if(!juce::isPositiveAndBelow(i,50))return;
    program=i;for(int k=0;k<8;++k){auto* p=state.getParameter(ids[k]);p->setValueNotifyingHost(k==7?0.f:p->convertTo0to1(factory[i].values[k]));}
}
void BlackHole::getStateInformation(juce::MemoryBlock& data){auto v=state.copyState();v.setProperty("program",program.load(),nullptr);if(auto x=v.createXml())copyXmlToBinary(*x,data);}
void BlackHole::setStateInformation(const void* ptr,int len){if(auto x=getXmlFromBinary(ptr,len)){auto v=juce::ValueTree::fromXml(*x);if(v.hasType(state.state.getType())){program=juce::jlimit(0,49,int(v.getProperty("program",0)));state.replaceState(v);}}}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new BlackHole;}

