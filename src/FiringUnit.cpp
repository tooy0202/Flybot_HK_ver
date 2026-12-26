#include "vex.h"
#include "RobotConfig.h"
#include "FiringUnit.h"
#include "AutoCode.h"
#include "ComboCode.h"

using namespace vex;
bool Im_reload = false;

void Reload()
{
    Im_reload = true;
    printf("\ngetRR");
    FiringUnit.setVelocity(127, pct);
    FiringUnit.setMaxTorque(127, pct);
    FiringUnit.setStopping(brake);
    FiringUnit.spin(reverse);
    wait(0.2, sec);
    while (fabs(FiringUnit.velocity(pct)) > 2)
    {
        wait(5, msec);
    }
    // wait(100, msec);
    if (!AutoShootRuning)
    {
        FiringUnit.stop();
        FiringUnit.spin(reverse);
        wait(150, msec);
        FiringUnit.stop();
    }
    Im_reload = false;
}

void shootDm()
{
    Brain.resetTimer();
    // --------- shoot --------------
    FiringUnit.spin(forward);
    wait(1.5, seconds);
    // --------- Start Exit ---------
    reload_Now = true;
}