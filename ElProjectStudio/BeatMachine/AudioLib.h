#ifndef AUDIOLIB_H
#define AUDIOLIB_H

struct Buffer {
    const float* ptr;
    int size;
};

struct Bank {
    Buffer buffer;
    int itr;
    bool active;
};

class PolySampler {
    public:
        void Init(float sr);
        float Process();
        void addPlayback(Buffer buffer);
        void setAmp(float amp);
        float getAmp();
        float getTime();
    private:
        Bank bank[8];
        float sr;
        float amp;
        int time;
};

class BeatMachine {
    public:
        void Init(PolySampler* polySampler, float sr);
        
        void setBeatsPerMinute(int bpm);
        void setBeatsPerMesaure(int bpm);
        void setSubDivsion(int subDivison);
        void setActive(bool active);
        
        int getBeatsPerMinute();
        int getBeatsPerMeasure();
        int getSubDivison();
        bool getActive();
        int getCurrentBeat();
        int getCurrentSubdivison();

        void Process();
    private:
        int beatsPerMinute;
        int beatsPerMeasure;
        int subDivison;
        bool active;
        float sr;
        
        PolySampler* polySampler;
        Buffer highWoodBlock;
        Buffer midWoodBlock;
        Buffer lowWoodBlock;

        int timeCounter;
        int timeBetweenMeasures;
        int timeBetweenBeats;
        int timeBetweenSubDivison;

        int nextDownbeat;
        int nextBeat;
        int nextUpbeat;

        int currentBeat;
        int currentSubdivison;

        void resetAuxillary();
        void updateBeatTimes();
};

#endif