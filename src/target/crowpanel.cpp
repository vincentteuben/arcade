// Reuse the accepted, unmodified RAITH hardware backend.
#include "raith/src/crowpanel.cpp"

void setup(){
    Serial.begin(115200);
    delay(300);
    Serial.println("ATUM / RAITH / CrowPanel | Arcade");
}
void loop(){
    static bool started=false;
    if(!started){
        started=true;
        if(!raith::run_crowpanel(frame))Serial.println("RAITH Arcade CrowPanel | FAIL");
    }
    delay(1000);
}
