class M5StickS3App {
    virtual void init() = 0;
    virtual void onButtonAPressed() = 0;
    virtual void onButtonBPressed() = 0;
    virtual void onAboutToSleep() = 0;
};

 class UI {
    virtual void update() = 0;
 };

 