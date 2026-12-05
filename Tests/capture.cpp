#include "Plugin.h"
#include <iostream>
// Capture the actual editor after setting host parameters. This shares both
// audio processor and editor sources with the AU and VST3 targets.
int main(int argc,char** argv){
    juce::ScopedJuceInitialiser_GUI gui;
    if(argc!=2)return 1;
    juce::File output=juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1]));
    if(output.createDirectory().failed())return 2;
    BlackHole processor;
    processor.prepareToPlay(48000,512);
    for(int state=0;state<2;++state){
        if(state)for(auto id:BlackHole::ids)processor.state.getParameter(id)->setValueNotifyingHost(1.f);
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        for(int w:{640,960,1536}){
            editor->setSize(w,w*5/8);
            float scale=w==1536?1.5f:1.f;
            auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,scale);
            if(!image.isValid()||image.getWidth()!=int(w*scale))return 3;
            auto file=output.getChildFile(juce::String(state?"extreme-":"default-")+juce::String(image.getWidth())+".png");
            auto stream=file.createOutputStream();
            if(!stream||!stream->setPosition(0)||!juce::PNGImageFormat().writeImageToStream(image,*stream))return 4;
            if(stream->truncate().failed())return 5;
        }
    }
    return 0;
}

