#include <mutex>

class Timeline {
    private:
    std::mutex m; //if tics can change size and the game is multithreaded
    int64_t start_time; //the time of the *anchor when created
    int64_t last_time; 
    int64_t delta; 
    double tic; //units of anchor timeline per step
    double timeScale;
    bool unpaused;
    Timeline *anchor;
    std::mutex mtx;

    public:
    Timeline(Timeline *anchor, int64_t tic);
    Timeline();
    int64_t getTime();
    void pause();
    void unpause();
    void changeTic(double tic);
    //bool isPaused();
    void update();
    double ds();
    void setScale(double scale);
};