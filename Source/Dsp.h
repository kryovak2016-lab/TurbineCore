#pragma once
#include <JuceHeader.h>
namespace turbine_dsp {
inline float db2gain(float db){ return std::pow(10.f,db/20.f); }
inline float clampf(float v,float lo,float hi){ return juce::jlimit(lo,hi,v); }
struct Biquad{
    float b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
    void reset(){x1=x2=y1=y2=0;}
    inline float tick(float x){float y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;}
    void norm(float a0){b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0;}
    void peak(float sr,float f,float q,float db){
        float A=std::pow(10.f,db/40.f),w=2.f*juce::MathConstants<float>::pi*f/sr,al=std::sin(w)/(2.f*q),c=std::cos(w);
        b0=1+al*A;b1=-2*c;b2=1-al*A;float a0=1+al/A;a1=-2*c;a2=1-al/A;norm(a0);}
    void shelf(float sr,float f,float db,bool hi){
        float A=std::pow(10.f,db/40.f),w=2.f*juce::MathConstants<float>::pi*f/sr,c=std::cos(w),s=std::sin(w),al=s/2.f*std::sqrt(2.f),t=2.f*std::sqrt(A)*al;
        if(!hi){b0=A*((A+1)-(A-1)*c+t);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-t);
            float a0=(A+1)+(A-1)*c+t;a1=-2*((A-1)+(A+1)*c);a2=(A+1)+(A-1)*c-t;norm(a0);}
        else{b0=A*((A+1)+(A-1)*c+t);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)-(A-1)*c-t);
            float a0=(A+1)-(A-1)*c+t;a1=2*((A-1)-(A+1)*c);a2=(A+1)-(A-1)*c-t;norm(a0);}}
    void bp(float sr,float f,float q){
        float w=2.f*juce::MathConstants<float>::pi*f/sr,al=std::sin(w)/(2.f*q),c=std::cos(w);
        b0=al;b1=0;b2=-al;float a0=1+al;a1=-2*c;a2=1-al;norm(a0);}
};
struct SVF{
    float ic1=0,ic2=0,g=1,k=1,a1=0,a2=0,a3=0;
    void set(float sr,float f,float q){f=clampf(f,20.f,sr*0.45f);
        g=std::tan(juce::MathConstants<float>::pi*f/sr);k=1.f/jmax(q,0.3f);
        a1=1.f/(1.f+g*(g+k));a2=g*a1;a3=g*a2;}
    void reset(){ic1=ic2=0;}
    inline void tick(float x,float& lp,float& bp,float& hp){
        float v3=x-ic2,v1=a1*ic1+a2*v3,v2=ic2+a2*ic1+a3*v3;
        ic1=2*v1-ic1;ic2=2*v2-ic2;lp=v2;bp=v1;hp=x-k*v1-v2;}
};
struct Adsr{
    enum Stage{Idle,Att,Dec,Sus,Rel} stage=Idle;
    float env=0,a=0,d=0,s=1,r=0,sr=44100;
    float coef(float t){return t<=0?1.f:1.f-std::exp(-1.f/(t*sr));}
    void set(float A,float D,float S,float R,float sampleRate){a=A;d=D;s=S;r=R;sr=sampleRate;}
    void on(){stage=Att;}
    void off(){if(stage!=Idle)stage=Rel;}
    inline float tick(){
        switch(stage){
            case Att:env+=1.f/(jmax(a,0.001f)*sr);if(env>=1){env=1;stage=Dec;}break;
            case Dec:env+=(s-env)*coef(d);if(std::abs(env-s)<0.001f)stage=Sus;break;
            case Sus:env=s;break;
            case Rel:env+=(0-env)*coef(r);if(env<0.0005f){env=0;stage=Idle;}break;
            default:env=0;}
        return env;}
    bool active()const{return stage!=Idle;}
};
struct Lfo{
    float phase=0,sh=0;juce::Random rnd;
    inline float tick(float inc,int wave){
        phase+=inc;if(phase>=1){phase-=1;sh=rnd.nextFloat()*2-1;}
        switch(wave){
            case 0:return std::sin(2.f*juce::MathConstants<float>::pi*phase);
            case 1:return 4.f*std::abs(phase-0.5f)-1.f;
            case 2:return 2.f*phase-1.f;
            case 3:return phase<0.5f?1.f:-1.f;
            default:return sh;}}
};
struct FanEngine{
    std::vector<float> mod,gate;
    float phase=0,slowPhase=0,noise=0,shVal=1,shPhase=0,visPhase=0;
    float phase2=0; // For Dual Rotor
    float runawayInc=0; // For Runaway
    float pressureRamp=0; // For Pressure Release
    float stepTimer=0; int currentStep=0;
    bool seqSteps[8]={true,false,true,false, true,true,false,true};
    juce::Random rnd;float sr=44100;
    void prepare(double sampleRate,int maxBlock){sr=(float)sampleRate;mod.resize(maxBlock);gate.resize(maxBlock);}
    void setSequencer(bool* steps){for(int i=0;i<8;++i)seqSteps[i]=steps[i];}
    void process(int n,float rateHz,int mode,float intensity,float turb,float duty,
                 float swing,float rot,float bpm,float ppq,bool sync,int div,
                 float pressure,bool reverse,float seqRateMult){
        float beatsPerSec=bpm/60.f;
        float rate=sync?beatsPerSec/P::divBeats[div]:rateHz;
        float inc=rate/sr,slowInc=inc*0.25f;
        float stepDuration = sync ? (60.0f / bpm) / (4.0f * seqRateMult) : (1.0f / (rateHz * seqRateMult));
        
        for(int i=0;i<n;++i){
            phase+=inc;if(phase>=1)phase-=1;
            slowPhase+=slowInc;if(slowPhase>=1)slowPhase-=1;
            
            stepTimer += 1.0f/sr;
            if(stepTimer >= stepDuration) {
                stepTimer -= stepDuration;
                currentStep = (currentStep + 1) % 8;
            }
            float seqVal = seqSteps[currentStep] ? 1.0f : 0.0f;

            float gph=phase;if((int)std::floor(phase*2.f)%2==1)gph=clampf(phase-swing*0.25f,0.f,1.f);
            float m=0;
            float blade=0.5f+0.5f*std::sin(2.f*juce::MathConstants<float>::pi*(phase*9.f*jmax(rot,0.05f)));
            
            switch(mode){
                case 0:m=0.85f+0.15f*std::sin(2.f*juce::MathConstants<float>::pi*slowPhase);break;
                case 1:m=(gph<duty)?1.f:0.15f;break;
                case 2:m=(slowPhase<0.35f)?blade:0.1f;break;
                case 3:m=blade;break;
                case 4:m=0.5f+0.3f*std::sin(2.f*juce::MathConstants<float>::pi*phase)
                          +0.2f*std::sin(2.f*juce::MathConstants<float>::pi*phase*1.37f);break;
                case 5:shPhase+=inc*2.f;if(shPhase>=1){shPhase-=1;shVal=rnd.nextFloat()<duty?1.f:0.05f;}m=shVal;break;
                case 6:noise+=0.35f*(rnd.nextFloat()*2-1-noise);
                        m=0.5f+0.3f*std::sin(2.f*juce::MathConstants<float>::pi*slowPhase)+0.5f*noise;break;
                // NEW ADVANCED MODES
                case 7: // Misfire
                    if(rnd.nextFloat() < 0.15f) phase -= inc * 2.f;
                    m = 0.5f + 0.5f * std::sin(2.f * juce::MathConstants<float>::pi * phase);
                    m += (rnd.nextFloat() - 0.5f) * 0.3f;
                    break;
                case 8: // Afterburner
                    m = 0.8f + 0.2f * std::sin(2.f * juce::MathConstants<float>::pi * phase * 4.f);
                    m += noise * 0.6f; // Harmonic intensity/distortion
                    break;
                case 9: // Pressure Release
                    pressureRamp += 0.002f;
                    if(pressureRamp > 1.f) { pressureRamp = 0.f; m = 0.f; noise = 0.9f; } // Sudden drop + noise burst
                    else m = pressureRamp;
                    noise *= 0.95f;
                    break;
                case 10: // Dual Rotor
                    phase2 += inc * 1.37f; if(phase2>=1) phase2-=1;
                    m = 0.5f * (std::sin(2.f * juce::MathConstants<float>::pi * phase) + std::sin(2.f * juce::MathConstants<float>::pi * phase2));
                    break;
                case 11: // Breath Cycle
                    m = 0.5f + 0.5f * std::sin(2.f * juce::MathConstants<float>::pi * slowPhase * 0.5f);
                    break;
                case 12: // Turbine Runaway
                    runawayInc += 0.00001f;
                    if(runawayInc > 0.05f) runawayInc = 0.f;
                    m = 0.5f + 0.5f * std::sin(2.f * juce::MathConstants<float>::pi * (phase + runawayInc * i));
                    break;
            }
            noise+=0.2f*(rnd.nextFloat()*2-1-noise);
            m=clampf(m*(1-turb)+(0.5f+0.5f*noise)*turb,0.f,1.f);
            m=1.f-intensity*(1.f-m);
            
            m = m * seqVal * pressure;
            if(reverse) m = 1.0f - m;

            mod[i]=m;gate[i]=(gph<duty)?1.f:0.f;
            visPhase+=(rateHz*0.15f*jmax(rot,0.05f))/sr;if(visPhase>=1)visPhase-=1;
        }
    }
};
struct StereoDelay{
    std::vector<float> bufL,bufR;int w=0;float sr=44100;
    void prepare(double s){sr=(float)s;bufL.assign((size_t)(sr*2.5f),0);bufR=bufL;w=0;}
    inline float read(std::vector<float>& b,float d){
        float r=(float)w-d;while(r<0)r+=b.size();
        int i0=(int)r%b.size(),i1=(i0+1)%b.size();float f=r-std::floor(r);
        return b[i0]+(b[i1]-b[i0])*f;}
    inline void tick(float& L,float& R,float time,float fb,bool ping,float mix){
        float d=clampf(time*sr,1,(float)bufL.size()-2);
        float dl=read(bufL,d),dr=read(bufR,d);
        bufL[w]=L+dl*fb*(ping?0.f:1.f)+dr*fb*(ping?1.f:0.f);
        bufR[w]=R+dr*fb*(ping?0.f:1.f)+dl*fb*(ping?1.f:0.f);
        w=(w+1)%bufL.size();L+=dl*mix;R+=dr*mix;}
};
struct RhythmGate{
    float phase=0,smooth=0;
    inline void tick(float& L,float& R,float rateHz,float depth,float swing,float sr){
        phase+=rateHz/sr;if(phase>=1)phase-=1;
        float gph=phase;if((int)std::floor(phase*2.f)%2==1)gph=clampf(phase-swing*0.25f,0.f,1.f);
        float g=(gph<0.5f)?1.f:0.f;
        smooth+=(g-smooth)*0.02f;
        float m=1.f-depth+depth*smooth;L*=m;R*=m;}
};
} // namespace turbine_dsp
