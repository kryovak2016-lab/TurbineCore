#pragma once
#include <JuceHeader.h>

// Validated jet/air-column flute model. family: 0 bamboo 1 shakuhachi 2 pan 3 ocarina 4 shell
struct ModelFlute{
    float sr=44100,freq=440,D=100,pole=0.5f,b0=0.5f,refl=0.98f;
    float noiseGain=0.3f,asym=0.08f,vibDepth=0.04f,gLo=1.05f,gHi=1.5f;
    std::vector<float> buf;int w=0;float lp=0,vibPh=0;juce::Random rnd;
    
    void setFamily(int fam){
        switch(fam){
            case 1:noiseGain=0.5f;asym=0.12f;vibDepth=0.07f;pole=0.5f;break;
            case 2:noiseGain=0.15f;asym=0.05f;pole=0.6f;gHi=1.4f;break;
            case 3:noiseGain=0.08f;asym=0.03f;pole=0.7f;gHi=1.3f;break;
            case 4:noiseGain=0.4f;asym=0.15f;pole=0.45f;break;
            default:noiseGain=0.3f;asym=0.08f;pole=0.5f;gHi=1.5f;break;}
        b0=1-pole;}
        
    void setNote(float f,float sampleRate,int fam){
        sr=sampleRate;freq=f;setFamily(fam);
        float w0=2*juce::MathConstants<float>::pi*f/sr;
        float re=1-pole*std::cos(w0),im=pole*std::sin(w0);
        float pd=-std::atan2(im,re)/w0;
        D=(sr/f)*0.5f-pd-1.0f;
        buf.assign((size_t)(D+8),0.f);w=0;lp=0;}
        
    inline float tick(float breath,float env){
        breath=juce::jlimit(0.05f,1.0f,breath);
        float jetGain=gLo+(gHi-gLo)*breath;
        float nz=rnd.nextFloat()*2-1;
        vibPh+=5.5f/sr;if(vibPh>=1)vibPh-=1;
        float drive=breath*env*(0.02f+noiseGain*nz+vibDepth*std::sin(2*juce::MathConstants<float>::pi*vibPh));
        float r=(float)w-D;while(r<0)r+=buf.size();
        int i0=(int)r%buf.size(),i1=(i0+1)%buf.size();float fr=r-std::floor(r);
        float boreLast=buf[i0]+(buf[i1]-buf[i0])*fr;
        lp=b0*boreLast+pole*lp;
        float u=drive-refl*lp;
        float x=juce::jlimit(-1.f,1.f,u);
        float nl=jetGain*(x-x*x*x+asym*x*x);
        buf[w]=nl;w=(w+1)%buf.size();
        return (0.55f*lp+0.05f*breath*env*nz)*(0.35f+0.65f*breath);}
};
