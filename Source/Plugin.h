#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <limits>
#include "Engine.h"
#include "Presets.h"
class BlackHole final : public juce::AudioProcessor {
public:
    using AP=juce::AudioProcessorValueTreeState;
    inline static constexpr const char* ids[]={"gravity","pull","event_horizon","mass","time","motion","mix","freeze","bypass"};
    AP state;
    std::array<std::atomic<float>*,9> raw{};
    std::atomic<float> meter{0};
    std::atomic<int> program{0};
    BlackHole();
    void prepareToPlay(double,int) override;
    void releaseResources() override;
    void reset() override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorParameter* getBypassParameter()const override{return state.getParameter("bypass");}
    bool hasEditor()const override{return true;}
    juce::AudioProcessorEditor* createEditor()override;
    const juce::String getName()const override{return "BLACK HOLE";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{
        if(raw[7]->load(std::memory_order_relaxed)>.5f)
            return wrapperType==wrapperType_VST3?std::numeric_limits<double>::infinity():3600.;
        return 12.;
    }
    int getNumPrograms()override{return 50;}
    int getCurrentProgram()override{return program.load(std::memory_order_relaxed);}
    void setCurrentProgram(int)override;
    const juce::String getProgramName(int i)override{return juce::isPositiveAndBelow(i,50)?factory[i].name:"";}
    void changeProgramName(int,const juce::String&)override{}
    void getStateInformation(juce::MemoryBlock&)override;
    void setStateInformation(const void*,int)override;
private:
    static AP::ParameterLayout parameters();
    void run(juce::AudioBuffer<float>&,bool);
    std::array<Engine,2> engines;
};
