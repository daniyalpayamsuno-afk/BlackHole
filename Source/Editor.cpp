#include "Plugin.h"
#include <BinaryData.h>
namespace {
using namespace juce;
using Rect=Rectangle<float>;
const Colour aqua{0xffaef2eb},ink{0xffdce2e1};
Image texture(const char* key){int n=0;auto p=BinaryData::getNamedResource(key,n);return p?ImageCache::getFromMemory(p,n):Image{};}
void blit(Graphics& g,const Image& img,Rect r){g.setColour(Colours::white);g.drawImage(img,r,RectanglePlacement::stretchToFit);}
void lettering(Graphics& g,String s,Rect box,float height,float tracking,Colour col=ink){
    Font f{FontOptions(height)};f.setExtraKerningFactor(tracking);g.setFont(f);g.setColour(col);
    g.drawText(s,box,Justification::centred,false);
}
struct DialStyle final:LookAndFeel_V4{
    Image big=texture("gravitycap_png"),small=texture("smallcap_png");
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float norm,float start,float end,Slider& slider)override{
        const bool large=w>200;auto box=Rect(float(x),float(y),float(w),float(h));auto c=box.getCentre();
        float rad=box.getWidth()/2-(large?11.f:5.f),a=start+norm*(end-start);
        auto rim=[&](float stop,float thickness,Colour colour){Path p;p.addCentredArc(c.x,c.y,rad,rad,0,start,stop,true);g.setColour(colour);g.strokePath(p,PathStrokeType(thickness));};
        rim(end,large?12.f:5.f,Colour(0xff263234));
        if(norm>0){for(int i=3;i>0;i--)rim(a,(large?12.f:5.f)+i*4,aqua.withAlpha(.025f));rim(a,large?12.f:5.f,aqua);}
        float diameter=2*(rad-(large?18.f:5.f));blit(g,large?big:small,Rect(diameter,diameter).withCentre(c));
        g.setColour(aqua);g.drawLine(c.x+std::sin(a)*diameter*.27f,c.y-std::cos(a)*diameter*.27f,c.x+std::sin(a)*diameter*.44f,c.y-std::cos(a)*diameter*.44f,large?5.f:2.7f);
        if(slider.hasKeyboardFocus(false)){g.setColour(aqua.withAlpha(.7f));g.drawRoundedRectangle(box.reduced(1),8,2);}
    }
};
class Surface final:public Component,private Timer{
    BlackHole& p;
    DialStyle style;
    std::array<Slider,7> knobs;
    std::array<std::unique_ptr<BlackHole::AP::SliderAttachment>,7> links;
    ToggleButton freeze,bypass;
    std::unique_ptr<BlackHole::AP::ButtonAttachment> freezeLink,bypassLink;
    TextButton prev,next,choose,save;
    Image housing=texture("housing_png"),brand=texture("brand_png"),title=texture("wordmark_png"),nav=texture("nav_png"),saveImg=texture("savekey_png");
    Image freezeOff=texture("freezekey_png"),freezeOn=texture("freezekeyon_png"),bypassOff=texture("bypasskey_png"),bypassOn=texture("bypasskeyon_png");
    float animation=0,displayLevel=0;
    std::array<Image,7> legends;
    Image freezeLegend=texture("legendfreeze_png");
    const int cx[7]={269,1191,1434,1146,1320,1191,1434};
    const int cy[7]={469,274,274,516,516,767,767};
    const int diam[7]={456,136,136,116,116,136,136};
    const char* names[7]={"GRAVITY","PULL","EVENT HORIZON","MASS","TIME","MOTION","MIX"};
    File stored()const{
        auto dir=File::getSpecialLocation(File::userApplicationDataDirectory);
       #if JUCE_MAC
        dir=dir.getChildFile("Application Support");
       #endif
        return dir.getChildFile("DA Production/Black Hole/User.nullfield");
    }
    template<class ButtonType> void overlay(ButtonType& b,Rectangle<int> r,const String& name){
        b.setName(name);b.setTitle(name);b.setAlpha(0.f);addAndMakeVisible(b);b.setBounds(r);
    }
    void menu(){
        const int current=jlimit(0,49,p.program.load(std::memory_order_relaxed));
        PopupMenu m;for(int i=0;i<50;i++)m.addItem(i+1,factory[i].name,true,i==current);
        m.addSeparator();m.addItem(51,"Recall saved settings",stored().existsAsFile());
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&choose),[safe=Component::SafePointer<Surface>(this)](int id){
            if(!safe)return;
            if(id==51){MemoryBlock data;if(safe->stored().loadFileAsData(data))safe->p.setStateInformation(data.getData(),int(data.getSize()));}
            else if(id>0)safe->p.setCurrentProgram(id-1);
        });
    }
    void timerCallback()override{
        if(!freeze.getToggleState()){
            animation=std::fmod(animation+.013f*(.2f+p.raw[5]->load(std::memory_order_relaxed)*.02f),MathConstants<float>::twoPi);
            const float rawMeter=p.meter.load(std::memory_order_relaxed);
            const float level=std::isfinite(rawMeter)?std::clamp(rawMeter*4.f,0.f,1.f):0.f;
            displayLevel=.83f*displayLevel+.17f*level;
        }
        repaint();
    }
    void field(Graphics& g){
        Graphics::ScopedSaveState keep(g);g.reduceClipRegion(Rectangle<int>(526,149,501,737));
        float gravity=std::clamp(p.raw[0]->load(std::memory_order_relaxed)*.01f,0.f,1.f);
        float pull=std::clamp(p.raw[1]->load(std::memory_order_relaxed)/24.f,0.f,1.f);
        float centerY=579+305*gravity*(.5f+.5f*pull),centerX=777;
        const float mass=std::clamp(p.raw[3]->load(std::memory_order_relaxed)*.01f,0.f,1.f);
        const float horizon=std::clamp(p.raw[2]->load(std::memory_order_relaxed)*.01f,0.f,1.f);
        const float motion=std::clamp(p.raw[5]->load(std::memory_order_relaxed),0.f,100.f);
        const int count=150;Path dots;
        for(int i=0;i<count;++i){
            float a=float(i)*MathConstants<float>::twoPi/count;
            for(int j=1;j<=84;++j){
                float t=j/84.f,r=t*(.56f+.44f*t);
                float bend=a+.54f*t+.29f*std::sin(animation+a*3+t*7)*(.3f+motion*.007f);
                float x=centerX+std::cos(bend)*r*330;
                float y=centerY+std::sin(bend)*r*454-(centerY-500)*r;
                if(x<528||x>1027||y<151||y>884)continue;
                float size=(1.8f-.95f*t)*(.9f+.35f*mass+.68f*displayLevel);
                dots.addRectangle(x,y,size,size);
            }
        }
        g.setColour(aqua.withAlpha(std::clamp(.46f+.32f*displayLevel+.13f*(1-horizon),0.f,1.f)));g.fillPath(dots);
        ColourGradient halo(aqua.withAlpha(std::clamp(.16f+.28f*displayLevel,0.f,1.f)),centerX,centerY,Colours::transparentBlack,centerX+35,centerY,true);
        g.setGradientFill(halo);g.fillEllipse(centerX-40,centerY-40,80,80);
    }
public:
    explicit Surface(BlackHole& processor):p(processor){
        setSize(1584,990);
        const char* legendFiles[]={"legendgravity_png","legendpull_png","legendeventhorizon_png","legendmass_png","legendtime_png","legendmotion_png","legendmix_png"};
        for(int i=0;i<7;++i)legends[i]=texture(legendFiles[i]);
        for(int i=0;i<7;++i){auto& k=knobs[i];k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            k.setRotaryParameters(MathConstants<float>::pi*1.22f,MathConstants<float>::pi*2.78f,true);
            k.setLookAndFeel(&style);k.setName(names[i]);k.setTitle(names[i]);k.setWantsKeyboardFocus(true);
            addAndMakeVisible(k);
            k.setBounds(cx[i]-diam[i]/2,cy[i]-diam[i]/2,diam[i],diam[i]);
            links[i]=std::make_unique<BlackHole::AP::SliderAttachment>(p.state,BlackHole::ids[i],k);
            k.setDoubleClickReturnValue(true,factory[0].values[i]);
        }
        overlay(freeze,{1428,492,120,55},"Freeze");overlay(bypass,{1421,44,118,50},"Bypass");
        freezeLink=std::make_unique<BlackHole::AP::ButtonAttachment>(p.state,"freeze",freeze);
        bypassLink=std::make_unique<BlackHole::AP::ButtonAttachment>(p.state,"bypass",bypass);
        overlay(prev,{989,44,43,50},"Previous preset");overlay(choose,{1032,44,232,50},"Preset menu");overlay(next,{1264,44,44,50},"Next preset");overlay(save,{1326,44,78,50},"Save user settings");
        prev.onClick=[this]{p.setCurrentProgram((jlimit(0,49,p.program.load(std::memory_order_relaxed))+49)%50);};
        next.onClick=[this]{p.setCurrentProgram((jlimit(0,49,p.program.load(std::memory_order_relaxed))+1)%50);};
        choose.onClick=[this]{menu();};
        save.onClick=[this]{auto file=stored();MemoryBlock data;p.getStateInformation(data);if(file.getParentDirectory().createDirectory() && file.replaceWithData(data.getData(),data.getSize()))save.setTitle("Settings saved");else AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"BLACK HOLE","Could not save user settings.");};
        startTimerHz(25);
    }
    ~Surface()override{stopTimer();for(auto& k:knobs)k.setLookAndFeel(nullptr);}
    void paint(Graphics& g)override{
        const int currentProgram=jlimit(0,49,p.program.load(std::memory_order_relaxed));
        const bool bypassed=bypass.getToggleState();
        blit(g,housing,{0,0,1584,990});blit(g,brand,{89,54,304,29});blit(g,title,{509,54,350,29});
        field(g);blit(g,nav,{987,43,324,52});blit(g,saveImg,{1325,43,79,52});blit(g,bypassed?bypassOn:bypassOff,{1418,42,121,54});
        lettering(g,String(factory[currentProgram].name).toUpperCase(),{1034,45,230,47},20,.08f);
        for(auto x:{1033.f,1264.f}){g.setColour(Colour(0xff465456));g.drawVerticalLine(int(x),49,88);}
        for(int i=0;i<2;++i){float x=i?1282.f:1019.f;Path triangle;triangle.addTriangle(x,60,x,78,x+(i?10:-10),69);g.setColour(ink);g.fillPath(triangle);}
        Path disk;disk.startNewSubPath(1354,57);disk.lineTo(1371,57);disk.lineTo(1377,63);disk.lineTo(1377,81);disk.lineTo(1354,81);disk.closeSubPath();g.setColour(ink);g.strokePath(disk,PathStrokeType(2));g.drawRect(1358,58,10,7,2);g.drawRect(1358,71,14,9,2);
        lettering(g,"BYPASS",{1421,43,116,52},18,.06f,bypassed?aqua:ink);
        for(int i=0;i<7;i++){
            int ly=i==0?737:i<=2?184:i<=4?440:678;
            int vy=i==0?797:i<=2?352:i<=4?589:845;
            auto& legend=legends[i];
            blit(g,legend,Rect(legend.getWidth()*.5f,legend.getHeight()*.5f).withCentre({float(cx[i]),float(ly)}));
            float value=p.raw[i]->load(std::memory_order_relaxed);String text=(i==1?String(CharPointer_UTF8("\xe2\x86\x93")):String())+String(value,(i==4||std::abs(value-std::round(value))>.04f)?1:0)+(i==1?" st":i==4?" s":"%");
            lettering(g,text,{float(cx[i]-105),float(vy-26),210,52},i==0?48.f:27.f,.015f,aqua);
        }
        blit(g,freezeLegend,Rect(freezeLegend.getWidth()*.5f,freezeLegend.getHeight()*.5f).withCentre({1486,441}));
        bool on=freeze.getToggleState();blit(g,on?freezeOn:freezeOff,{1427,492,124,57});
        lettering(g,on?"ON":"OFF",{on?1438.f:1481.f,498,52,43},19,.03f,on?aqua:ink);
        g.setColour(on?aqua:Colour(0xff8e999b));g.fillEllipse(on?1503.f:1441.f,504,34,34);
    }
};
class Editor final:public AudioProcessorEditor{
    Surface ui;
public:
    explicit Editor(BlackHole& p):AudioProcessorEditor(p),ui(p){addAndMakeVisible(ui);setResizable(true,true);setResizeLimits(640,400,2560,1600);getConstrainer()->setFixedAspectRatio(1.6);setSize(960,600);}
    void resized()override{ui.setTransform(AffineTransform::scale(getWidth()/1584.f,getHeight()/990.f));}
};
}
juce::AudioProcessorEditor* BlackHole::createEditor(){return new Editor(*this);}
