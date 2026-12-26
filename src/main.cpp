/*----------------------------------------------------------------------------*/
/*                                                                            */
/*    Module:       main.cpp                                                  */
/*    Author:       someone                                                   */
/*    Created:      10/30/2026, 9:17:01 AM                                    */
/*    Description:  IQ2 project                                               */
/*                                                                            */
/*----------------------------------------------------------------------------*/
#include "vex.h"
#include "RobotConfig.h"
#include "Drive.h"
#include "FiringUnit.h"
#include "L4_Action.h"
#include "Intake.h"
#include "ComboCode.h"
#include "AutoCode.h"
using namespace vex;

int TimeLimit()
{
    while (true)
    {
        // if (start)
        // {
        if (Brain.Timer.value() >= 60.0)
        {
            // if(Brain.Timer.value() >= 30.0){
            //     hand.pumpOff();
            // }
            Brain.programStop();
        }
        if (Controller.AxisD.position() > 80)
        {
            Brain.Screen.clearLine(4, 1);
            Brain.Screen.setCursor(4, 1);
            Brain.Screen.print("PWS: %.2f mm", disShoot);
            disShoot += 4;
            MaxWait += 1;
            LED.setColor(black);
            wait(200, msec);
            if (AutoShootRuning)
            {
                LED.setColor(red);
            }
            else
            {
                LED.setColor(green);
            }
        }
        else if (Controller.AxisD.position() < -80)
        {
            Brain.Screen.clearLine(4, 1);
            Brain.Screen.setCursor(4, 1);
            Brain.Screen.print("PWS: %.2f mm", disShoot);
            disShoot -= 4;
            MaxWait -= 1;
            LED.setColor(black);
            wait(200, msec);
            if (AutoShootRuning)
            {
                LED.setColor(red);
            }
            else
            {
                LED.setColor(green);
            }
        }
        Brain.Screen.setCursor(3, 1);
        Brain.Screen.print("Heading : %6.2f   ", headNow);
        // int dd = DT_Left.velocity(percent);
        // int ff = DT_Right.velocity(percent);
        // printf("\n%d", dd);
        // printf("\n%d", ff);
        // }
        wait(10, msec);
    }
    return 0;
}

int main()
{

    // start config
    vexcodeInit();

    // ============= start robot ================
    speedlimitOn = false;
    intake_Now = false;
    //
    DT_Left.setMaxTorque(100, pct);
    DT_Right.setMaxTorque(100, pct);
    //
    hand.retract(cylinder2);
    Grab = true;
    hand.pumpOff();
    // Start setup
    DT_Left.setStopping(brake);
    DT_Right.setStopping(brake);
    // Intake set zero position
    Intake.setVelocity(127, percent);
    Intake.setMaxTorque(100, percent);
    Intake.spin(forward);
    wait(1, sec);
    Intake.setMaxTorque(5, percent);
    Intake.setStopping(hold);
    wait(50, msec);
    Intake.stop();
    Intake.setPosition(0.0, deg);
    hand.pumpOn();
    // relord
    Reload();
    // L4down
    dumme.retract(cylinder1);
    L4_down();
    LED.setColor(green);
    // MotorSet
    SetVel_DtLeft_DtRight(3, 3);
    DT_Left.spin(reverse);
    DT_Right.spin(reverse);
    wait(1000, msec);
    CalibrateInertial();
    IntakeCheckUp_Down();
    // DriveTrainStop_SetStop(brake);
    // L4_up();
    // ============== action ==================
    // event Button
    // Controller.ButtonLUp.pressed(L4_Combo);
    // Controller.ButtonLDown.pressed(IntakeCheckUp_Down);
    // Controller.ButtonFUp.pressed(L4_Check_Up_Down);
    // Controller.ButtonFDown.pressed(IntakeBeanBag);
    // Controller.ButtonRUp.pressed(Shoot);
    // Controller.ButtonRDown.pressed(Auto_shot);
    // Controller.ButtonEUp.pressed(shootDm);
    // Controller.ButtonEDown.pressed(Intake_L4);
    // Controller.ButtonR3.pressed(Start_game);
    // Controller.ButtonL3.pressed(TurnRight);
    LED.pressed(Auto_runting);

    // task
    vex::task Intake_auto(getIntake);
    vex::task Reload_auto(getReload);
    // vex::task driveTask(drive);
    vex::task speedlimitTask(HeadNow);
    vex::task timeLimit(TimeLimit);
}