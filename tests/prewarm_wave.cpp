// Deterministic cache ownership test; actual worker threading remains a
// native Windows code path, tested by ordinary Windows smoke and reel.
#include "capture.cpp"
static void stepPaint(int ms){now=ticks+=ms;draw();}
static void idle(){dismiss();mouse={9000,9000};stepPaint(1600);for(int i=0;i<5;i++)stepPaint(80);}
int main(){
 initDemo(386);cfg.quiet=cfg.eco=0;book.follow=1;act(SILVER);act(VIEW_BODY);idle();
 TEST(prepared.wavePlate&&!waveArt);
 U* expect=prepared.wavePlate;
 U* reference=buildWavePlate();TEST(reference&&std::memcmp(expect,reference,4ULL*(LifeArt::n+LifeArt::fn))==0);release(reference);
 act(HELLO_WAVE);TEST(waveArt==expect&&!prepared.wavePlate&&fx.greetAt);
 stepPaint(1600);TEST(fx.greetRadius&&hitAt(fx.greetX,fx.greetY));
 act(VIEW_PEEK);TEST(!waveArt&&!prepared.wavePlate&&!fx.greetAt);
 act(VIEW_BODY);idle();TEST(prepared.wavePlate&&!waveArt);
 act(ECO);TEST(!prepared.wavePlate&&!waveArt);act(ECO);idle();TEST(prepared.wavePlate);
 act(KNIT);idle();TEST(!prepared.wavePlate);act(SILVER);idle();TEST(prepared.wavePlate);
 showPet(false);TEST(!prepared.wavePlate&&!waveArt);showPet(true);idle();TEST(prepared.wavePlate);
 // In-flight cancellation is represented by the post-completion job state.
 // Test ownership, not OS thread scheduling, by injecting an obsolete result.
 prepared.dropWave();TEST(!prepared.wavePlate);
 prepared.job={PreviewCache::waveKey,0,0,buildWavePlate()};TEST(prepared.job.image);
 prepared.obsolete=true;prepared.accept();TEST(!prepared.wavePlate&&!prepared.job.image&&!prepared.obsolete);
 // Failed decode cannot launch a request on every idle frame.
 prepared.job={PreviewCache::waveKey,0,0,nullptr};prepared.accept();
 TEST(prepared.waveRetryAt>now&&!prepared.requestWave());
 prepared.waveAttempts=2;prepared.waveRetryAt=0;TEST(!prepared.requestWave());
 // A ready result is always released on Close. Cold fallback remains valid.
 prepared.clear();TEST(!prepared.wavePlate&&!prepared.waveRetryAt&&!prepared.waveAttempts);
 act(HELLO_WAVE);TEST(waveArt&&!prepared.wavePlate&&fx.greetAt);
 freeFrame();TEST(!liveBytes&&!waveArt&&!prepared.wavePlate);
 std::printf("PASS derived wave prewarm lifecycle (%d checks)\n",checks);
}
