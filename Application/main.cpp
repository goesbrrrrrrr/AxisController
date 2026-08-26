#include <Application.h>
#include <Axis.h>

#include <al.h>
#include <al/Driver/Timer/SystemTimer.h>
#include <al/Threading/ThreadPreciseSleep.h>

using namespace al;
using namespace SMC;

void mainCpp() {

    Axis* axis = new Axis();
    axis->init();

    Application* app = new Application();
    app->run();
}

extern "C" void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim){
    if(htim == &PERFORMANCE_TIMER) {
        Driver::System::getHighResolutionTimer().onOutputCompareEvent(htim->Channel);
    }
    Axis::getInstance().onOCCallback(htim);
}

extern "C" void StartDefaultTask(void const * argument) {
    mainCpp();
}
