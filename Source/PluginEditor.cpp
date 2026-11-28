#include "PluginEditor.h"
namespace { const juce::Colour bg(0xff11151b),panel(0xff191f28),grid(0xff303946),accent(0xffe2a34b),text(0xffe9edf2),muted(0xff8994a3); }
DYNAQAudioProcessorEditor::DYNAQAudioProcessorEditor(DYNAQAudioProcessor& p):AudioProcessorEditor(&p),audioProcessor(p){
 setSize(900,570); setResizable(true,true); setResizeLimits(720,520,1600,1200);
 auto setup=[this](juce::Slider& s,juce::Label& l,const juce::String& name,double lo,double hi,double step){
  addAndMakeVisible(s);s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,76,20);s.setRange(lo,hi,step);
  s.setColour(juce::Slider::rotarySliderFillColourId,accent);s.setColour(juce::Slider::thumbColourId,text);s.setColour(juce::Slider::textBoxTextColourId,text);s.setColour(juce::Slider::textBoxBackgroundColourId,panel);
  addAndMakeVisible(l);l.setText(name,juce::dontSendNotification);l.setColour(juce::Label::textColourId,muted);l.setJustificationType(juce::Justification::centred);
 };
 setup(frequency,freqLabel,"FREQUENCY",20,20000,1);setup(gain,gainLabel,"GAIN",-18,18,0.01);setup(q,qLabel,"Q",0.1,12,0.001);
 frequency.setSkewFactorFromMidPoint(1000.0);
 auto styleCombo=[this](juce::ComboBox& box){addAndMakeVisible(box);box.setColour(juce::ComboBox::backgroundColourId,panel);box.setColour(juce::ComboBox::textColourId,text);box.setColour(juce::ComboBox::outlineColourId,grid);};
 styleCombo(filterType);filterType.addItemList(DYNAQAudioProcessor::filterTypeNames,1);
 styleCombo(slopeType);slopeType.addItemList(DYNAQAudioProcessor::slopeNames,1);
 auto styleLabel=[this](juce::Label& l,const juce::String& name){addAndMakeVisible(l);l.setText(name,juce::dontSendNotification);l.setColour(juce::Label::textColourId,muted);l.setJustificationType(juce::Justification::centred);};
 styleLabel(typeLabel,"FILTER TYPE");styleLabel(slopeLabel,"SLOPE");styleLabel(qLabel,"Q");styleLabel(freqLabel,"FREQUENCY");styleLabel(gainLabel,"GAIN");
 addAndMakeVisible(enabled);enabled.setButtonText("BAND ACTIVE");enabled.setColour(juce::ToggleButton::textColourId,text);
 frequency.onValueChange=[this]{audioProcessor.setBandFrequency(selectedBand,(float)frequency.getValue());};
 gain.onValueChange=[this]{audioProcessor.setBandGain(selectedBand,(float)gain.getValue());};
 q.onValueChange=[this]{audioProcessor.setBandQ(selectedBand,(float)q.getValue());};
 filterType.onChange=[this]{audioProcessor.setBandType(selectedBand,filterType.getSelectedItemIndex());};
 slopeType.onChange=[this]{audioProcessor.setBandSlope(selectedBand,slopeType.getSelectedItemIndex());};
 enabled.onClick=[this]{audioProcessor.setBandEnabled(selectedBand,enabled.getToggleState());};
 addAndMakeVisible(brandLabel);brandLabel.setText("FISHCOW AUDIOLAB",juce::dontSendNotification);brandLabel.setColour(juce::Label::textColourId,muted);brandLabel.setFont(juce::Font(11.0f,juce::Font::bold));
 addAndMakeVisible(nameLabel);nameLabel.setText("DYNA-Q",juce::dontSendNotification);nameLabel.setColour(juce::Label::textColourId,text);nameLabel.setFont(juce::Font(25.0f,juce::Font::bold));
 selectBand(0);startTimerHz(20);
}
void DYNAQAudioProcessorEditor::selectBand(int b){
 selectedBand=juce::jlimit(0,DYNAQAudioProcessor::bandCount-1,b);
 // Selecting a grey/bypassed node activates it, making its response immediately visible.
 if(!audioProcessor.getBandEnabled(selectedBand))audioProcessor.setBandEnabled(selectedBand,true);
 syncControls();
}
void DYNAQAudioProcessorEditor::syncControls(){
 frequency.setValue(audioProcessor.getBandFrequency(selectedBand),juce::dontSendNotification);
 gain.setValue(audioProcessor.getBandGain(selectedBand),juce::dontSendNotification);
 q.setValue(audioProcessor.getBandQ(selectedBand),juce::dontSendNotification);
 filterType.setSelectedItemIndex(audioProcessor.getBandType(selectedBand),juce::dontSendNotification);
 slopeType.setSelectedItemIndex(audioProcessor.getBandSlope(selectedBand),juce::dontSendNotification);
 slopeType.setEnabled(audioProcessor.getBandType(selectedBand)==3||audioProcessor.getBandType(selectedBand)==4);
 enabled.setToggleState(audioProcessor.getBandEnabled(selectedBand),juce::dontSendNotification);
}
float DYNAQAudioProcessorEditor::frequencyToX(float hz)const{
 return(float)graphArea.getX()+std::log(juce::jlimit(20.0f,20000.0f,hz)/20.0f)/std::log(1000.0f)*(float)graphArea.getWidth();
}
float DYNAQAudioProcessorEditor::gainToY(float db)const{return(float)graphArea.getCentreY()-db/18.0f*(float)graphArea.getHeight()*0.5f;}
float DYNAQAudioProcessorEditor::xToFrequency(float x)const{
 float t=juce::jlimit(0.0f,1.0f,(x-graphArea.getX())/(float)graphArea.getWidth());return 20.0f*std::pow(1000.0f,t);
}
float DYNAQAudioProcessorEditor::yToGain(float y)const{return juce::jlimit(-18.0f,18.0f,(graphArea.getCentreY()-y)/(float)graphArea.getHeight()*36.0f);}
void DYNAQAudioProcessorEditor::paint(juce::Graphics& g){
 g.fillAll(bg);g.setColour(panel);g.fillRoundedRectangle(graphBounds.toFloat(),10.0f);g.setColour(grid);
 for(int i=0;i<=8;++i){float x=graphArea.getX()+graphArea.getWidth()*i/8.0f;g.drawVerticalLine((int)x,(float)graphArea.getY(),(float)graphArea.getBottom());}
 for(int db=-18;db<=18;db+=6){float y=gainToY((float)db);g.drawHorizontalLine((int)y,(float)graphArea.getX(),(float)graphArea.getRight());g.setColour(text);g.setFont(11.0f);g.drawText((db>0?"+":"")+juce::String(db)+" dB",graphBounds.getX()+5,(int)y-8,38,16,juce::Justification::right);g.setColour(grid);}
 g.setColour(muted);g.setFont(11.0f);const juce::String labels[]={"20 Hz","50","100","500","1k","5k","10k","20k"};
 for(int i=0;i<8;++i)g.drawText(labels[i],(int)(graphArea.getX()+graphArea.getWidth()*i/7.0f-20),graphArea.getBottom()+7,45,16,juce::Justification::centred);
 g.setColour(juce::Colour(0xff596575));g.drawHorizontalLine(graphArea.getCentreY(),(float)graphArea.getX(),(float)graphArea.getRight());
 juce::Path curve;bool started=false;
 for(int x=0;x<=graphArea.getWidth();++x){
  float hz=xToFrequency((float)(graphArea.getX()+x)),total=0;
  for(int b=0;b<DYNAQAudioProcessor::bandCount;++b){
   if(!audioProcessor.getBandEnabled(b))continue;
   float f=audioProcessor.getBandFrequency(b),qv=audioProcessor.getBandQ(b),db=audioProcessor.getBandGain(b),oct=std::log2(hz/f);
   int type=audioProcessor.getBandType(b),slope=audioProcessor.getBandSlope(b);
   switch(type){
    case 1:total+=db/(1.0f+std::exp(juce::jlimit(-30.0f,30.0f,oct*qv*3.0f)));break;
    case 2:total+=db/(1.0f+std::exp(juce::jlimit(-30.0f,30.0f,-oct*qv*3.0f)));break;
    case 3:total+=-float(6*(slope+1))*juce::jlimit(0.0f,3.0f,std::log2(juce::jmax(1.0f,hz/f)));break;
    case 4:total+=-float(6*(slope+1))*juce::jlimit(0.0f,3.0f,std::log2(juce::jmax(1.0f,f/hz)));break;
    case 5:total+=-18.0f*std::exp(-0.5f*std::pow(oct*qv*2.0f,2.0f));break;
    case 6:total+=-18.0f*(1.0f-std::exp(-0.5f*std::pow(oct*qv*1.8f,2.0f)));break;
    default:total+=db*std::exp(-0.5f*std::pow(oct*qv*1.65f,2.0f));break;
   }
  }
  float y=gainToY(juce::jlimit(-18.0f,18.0f,total));
  if(!started){curve.startNewSubPath((float)(graphArea.getX()+x),y);started=true;}else curve.lineTo((float)(graphArea.getX()+x),y);
 }
 g.setColour(accent.withAlpha(0.95f));g.strokePath(curve,juce::PathStrokeType(2.2f));
 for(int b=0;b<DYNAQAudioProcessor::bandCount;++b){
  float x=frequencyToX(audioProcessor.getBandFrequency(b)),y=gainToY(audioProcessor.getBandGain(b));bool on=audioProcessor.getBandEnabled(b);
  g.setColour(b==selectedBand?accent:(on?accent.withAlpha(0.72f):muted.withAlpha(0.35f)));g.fillEllipse(x-6,y-6,12,12);g.setColour(bg);g.drawEllipse(x-6,y-6,12,12,1.5f);
  g.setColour(on?text:muted);g.setFont(10.0f);g.drawText(juce::String(b+1),(int)x-5,(int)y-23,10,13,juce::Justification::centred);
 }
}
void DYNAQAudioProcessorEditor::resized(){
 auto area=getLocalBounds().reduced(24);auto header=area.removeFromTop(52);
 brandLabel.setBounds(header.removeFromRight(190));nameLabel.setBounds(header.removeFromLeft(180));area.removeFromTop(12);
 graphBounds=area.removeFromTop((int)(area.getHeight()*0.66f)).reduced(4,4);
 graphArea=graphBounds.withTrimmedLeft(48).reduced(8,8);
 area.removeFromTop(14);auto controls=area;const int w=controls.getWidth()/6;
 auto place=[&](juce::Slider& s,juce::Label& l,int i){auto r=controls.withX(controls.getX()+i*w).withWidth(w);l.setBounds(r.removeFromTop(18));s.setBounds(r.reduced(6,0));};
 place(frequency,freqLabel,0);place(gain,gainLabel,1);place(q,qLabel,2);
 auto typeArea=controls.withX(controls.getX()+3*w).withWidth(w);typeLabel.setBounds(typeArea.removeFromTop(18));filterType.setBounds(typeArea.reduced(5,24).withHeight(28));
 auto slopeArea=controls.withX(controls.getX()+4*w).withWidth(w);slopeLabel.setBounds(slopeArea.removeFromTop(18));slopeType.setBounds(slopeArea.reduced(5,6).withHeight(28));
 enabled.setBounds(controls.getX()+5*w+4,controls.getY()+30,w-8,30);
}
void DYNAQAudioProcessorEditor::mouseDown(const juce::MouseEvent& e){
 if(!graphArea.contains(e.getPosition()))return;
 int closest=0;float distance=1.0e9f;
 for(int b=0;b<DYNAQAudioProcessor::bandCount;++b){
  float dx=frequencyToX(audioProcessor.getBandFrequency(b))-e.x,dy=gainToY(audioProcessor.getBandGain(b))-e.y,d=dx*dx+dy*dy;
  if(d<distance){distance=d;closest=b;}
 }
 selectBand(closest);mouseDrag(e);
}
void DYNAQAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e){
 if(!graphArea.contains(e.getPosition()))return;
 audioProcessor.setBandFrequency(selectedBand,xToFrequency((float)e.x));audioProcessor.setBandGain(selectedBand,yToGain((float)e.y));syncControls();
}
void DYNAQAudioProcessorEditor::timerCallback(){repaint(graphBounds);}
