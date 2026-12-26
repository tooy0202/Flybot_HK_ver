#include "vex.h"
#include "RobotConfig.h"
#include "Drive.h"
#include "FiringUnit.h"
#include "L4_Action.h"
#include "Intake.h"
#include "ComboCode.h"
#include "AutoCode.h"

using namespace vex;

// ========== Robot Config ==========
const double BB_PI = 3.141592653589793;

const double BB_ROBOT_LENGTH = 400.0;
const double BB_ROBOT_WIDTH = 270.0;

const double BB_TARGET_X = -620.0;
const double BB_TARGET_Y = 30.0;

const double BB_CLEARANCE = 110.0;

double headNow = 0;
double disback = 0;
double distanceNow = 0;

bool reload_Now, intake_Now;

// ========== Calculate Back Distance ==========
double CalculateBackDistance()
{
    double halfL = BB_ROBOT_LENGTH / 2.0;
    double halfW = BB_ROBOT_WIDTH / 2.0;

    double radius = sqrt(
        halfL * halfL +
        halfW * halfW);

    return radius - halfL + BB_CLEARANCE;
}

// ========== Calculate BB Heading ==========
double CalculateBBHeading(double hitHeading,
                          double backDis)
{
    double rad = hitHeading * BB_PI / 180.0;

    double centerDis =
        BB_ROBOT_LENGTH / 2.0 + backDis;

    double robotX = -centerDis * sin(rad);
    double robotY = centerDis * cos(rad);

    double dx = BB_TARGET_X - robotX;
    double dy = BB_TARGET_Y - robotY;

    double heading =
        atan2(dx, -dy) * 180.0 / BB_PI;

    if (heading < 0)
        heading += 360.0;

    return heading;
}

// ========== Calculate BB Distance ==========
double CalculateBBDistance(double hitHeading,
                           double backDis)
{
    double rad = hitHeading * BB_PI / 180.0;

    double centerDis =
        BB_ROBOT_LENGTH / 2.0 + backDis;

    double robotX = -centerDis * sin(rad);
    double robotY = centerDis * cos(rad);

    double dx = BB_TARGET_X - robotX;
    double dy = BB_TARGET_Y - robotY;

    double distance = sqrt(dx * dx + dy * dy);

    // ชดเชยระยะกึ่งกลางถึงหน้าหุ่น
    distance -= BB_ROBOT_LENGTH / 2.0;

    return (distance > 0) ? distance : 0;
}

void CalibrateInertial()
{
    // start calibration
    Brain.Screen.clearScreen();
    Brain.Screen.setCursor(1, 1);
    Brain.Screen.print("Calibrating...");
    // start calibration
    hand.pumpOff();
    wait(0.2, sec);
    LED.setColor(red);
    BrainInertial.calibrate();
    // wait.....
    while (BrainInertial.isCalibrating())
    {
        Brain.Screen.setCursor(2, 1);
        Brain.Screen.print("Please wait...   ");
        wait(20, msec);
    }
    // calibration complete
    LED.setColor(green);
    wait(1000, msec);
    hand.pumpOn();
    Brain.Screen.clearScreen();
    Brain.Screen.setCursor(1, 1);
    Brain.Screen.print("Calibration Done!");
}

double ComputeTurnSpeed(double absErr, double maxSpeed)
{
    double minSpeed = maxSpeed * 0.2;
    double maxErrForScale = 95.0;

    double t = absErr / maxErrForScale;
    if (t > 1.0)
        t = 1.0;

    // curve: make small errors give much smaller speeds
    t = t * t; // square makes the curve “steeper” near 0

    double speed = minSpeed + (maxSpeed - minSpeed) * t;
    return speed;
}

void TurnRight_h_v_m(double heading, double velocity, double momentum)
{
    while (true)
    {
        double current = BrainInertial.heading();
        double error = heading - current; // positive → need left turn
        double absErr = fabs(error);

        // ---- 1. Done / inside momentum zone ----
        if (absErr <= momentum)
        {
            DT_Left.setStopping(brake);
            DT_Right.setStopping(brake);
            DT_Left.stop();
            DT_Right.stop();

            while (DT_Left.velocity(vex::velocityUnits::pct) > 1)
                wait(10, msec);

            printf("Final heading: %d\n", (int)current);
            break;
        }

        // ---- 2. Slowdown system to prevent sliding ----
        double turnSpeed = ComputeTurnSpeed(absErr, velocity);
        // turnSpeed *= 0.9;
        if (turnSpeed < 10)
            turnSpeed = 10;

        DT_Left.setVelocity(turnSpeed, percent);
        DT_Right.setVelocity(turnSpeed, percent);

        // ---- 3. Actual turn left ----
        DT_Left.spin(forward);
        DT_Right.spin(reverse);

        wait(20, msec);
    }

    wait(0.1, seconds);
}

void TurnLeft_h_v_m(double heading, double velocity, double momentum)
{
    while (true)
    {
        double current = BrainInertial.heading();
        double error = heading - current; // negative → need right turn
        double absErr = fabs(error);

        // ---- 1. Done / inside momentum zone ----
        if (absErr <= momentum)
        {
            DT_Left.setStopping(brake);
            DT_Right.setStopping(brake);
            DT_Left.stop();
            DT_Right.stop();

            while (DT_Left.velocity(vex::velocityUnits::pct) > 1)
                wait(10, msec);

            printf("Final heading: %d\n", (int)current);
            break;
        }

        // ---- 2. Slowdown system to prevent sliding ----
        double turnSpeed = ComputeTurnSpeed(absErr, velocity);
        // turnSpeed *= 0.9;
        // if(turnSpeed < 10) turnSpeed = 10;

        DT_Left.setVelocity(turnSpeed, percent);
        DT_Right.setVelocity(turnSpeed, percent);

        // ---- 3. Actual turn right ----
        DT_Left.spin(reverse);
        DT_Right.spin(forward);

        wait(20, msec);
    }

    wait(0.1, seconds);
}

double CalculateDistance(double heading)
{
    const double PI = 3.141592653589793;

    const double width = 550.0;
    const double length = 690.0;

    // Convert Heading to Radian
    double rad = heading * PI / 180.0;

    double sinAngle = fabs(sin(rad));
    double cosAngle = fabs(cos(rad));

    // Calculate distance to each wall
    double disX = 1e9;
    double disY = 1e9;

    if (sinAngle > 0.000001)
        disX = width / sinAngle;

    if (cosAngle > 0.000001)
        disY = length / cosAngle;

    // Return nearest wall distance
    return (disX < disY) ? disX : disY;
}

void MoveToRedLine(double heading, double velocity)
{
    // ========== Robot Config ==========
    const double robotLength = 480.0;
    const double wheelCircumference = 200.0;
    const double gearRatio = 3.0;

    // ========== Calculate Distance ==========
    double distance = CalculateDistance(heading);

    double moveDistance = distance - robotLength;

    if (moveDistance <= 0)
        return;

    // ========== Convert mm to Motor Degree ==========
    double motorDegree =
        (moveDistance / wheelCircumference) * 360.0 / gearRatio;

    // ========== Debug ==========
    printf("\nHeading: %d", (int)heading);
    printf("\nTotal Distance: %d mm", (int)distance);
    printf("\nMove Distance: %d mm", (int)moveDistance);
    printf("\nMotor Degree: %d deg\n", (int)motorDegree);

    // ========== Start Moving ==========

    SetTorque_DtLeft_DtRight(100, 100);
    SetVel_DtLeft_DtRight(velocity, velocity);

    DT_Left.setStopping(brake);
    DT_Right.setStopping(brake);

    DT_Left.spinFor(reverse, motorDegree, deg, false);
    DT_Right.spinFor(reverse, motorDegree, deg, true);

    // ========== Stop ==========
    DriveTrainStop_SetStop(brake);
}

int getReload()
{
    while (true)
    {
        if (reload_Now)
        {
            Reload();
            reload_Now = !reload_Now;
        }
        wait(20, msec);
    }
    return 0;
}

int getIntake()
{
    while (true)
    {
        if (intake_Now)
        {
            if (Intake_action_now)
            {
                Intake_down();
            }
            else
            {
                Grab_Action();
                wait(0.1, sec);
                Intake_up();
                Intake_down();
            }
            intake_Now = !intake_Now;
        }
        wait(20, msec);
    }
    return 0;
}

int HeadNow()
{
    while (true)
    {
        headNow = BrainInertial.heading();
        distanceNow = distanceAuto.objectDistance(mm);
        disback = distanceBack.objectDistance(mm);
        wait(10, msec);
    }
}
void Forward_Reverse(directionType dir, double deg, double speedL, double speedR)
{
    SetVel_DtLeft_DtRight(speedL, speedR);
    DT_Left.spinFor(dir, deg, degrees, false);
    DT_Right.spinFor(dir, deg, degrees);
}
void Auto_runting()
{
    //====== Start ลูก 1
    DriveTrainStop_SetStop(coast);
    wait(50, msec);
    Forward_Reverse(forward, 100, 70, 70);
    wait(50, msec);
    DriveTrainStop_SetStop(brake);
    SetVel_DtLeft_DtRight(25, 25);
    DT_Left.spinFor(-50, deg, false);
    DT_Right.spinFor(50, deg);
    wait(50, msec);
    DriveTrainStop_SetStop(brake);
    SetVel_DtLeft_DtRight(40, 40);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(0.15, sec);
    Start_game();
    DriveTrainStop_SetStop(brake);
    //====== Start ลูก 2
    wait(200, msec);
    Forward_Reverse(forward, 100, 25, 25);
    DriveTrainStop_SetStop(brake);
    Intake_L4();
    Forward_Reverse(reverse, 40, 80, 80);
    wait(50, msec);
    SetVel_DtLeft_DtRight(25, 25);
    DT_Left.spinFor(-50, deg, false);
    DT_Right.spinFor(50, deg);
    // wait(50, msec);
    SetVel_DtLeft_DtRight(40, 40);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(500, msec);
    L4_Combo();
    wait(50, msec);
    // start ลูก L4 3
    MoveToRedLine(headNow, 25);
    wait(50, msec);
    TurnRight_h_v_m(3, 10, 2);
    //====
    while (distanceNow < 320)
    {
        SetVel_DtLeft_DtRight(30, 30);
        DT_Left.spin(forward);
        DT_Right.spin(forward);
    }
    DriveTrainStop_SetStop(brake);
    wait(50, msec);
    Intake_L4();
    Forward_Reverse(reverse, 150, 60, 60);
    TurnLeft_h_v_m(319, 20, 2);
    SetVel_DtLeft_DtRight(60, 60);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(500, msec);
    L4_Combo();

    // คำนวณค่าทั้งหมด
    double backDis = CalculateBackDistance();

    double targetHeading =
        CalculateBBHeading(headNow, backDis);

    double targetDis =
        CalculateBBDistance(headNow, backDis);

    // แปลงเป็นองศามอเตอร์
    double backDegree = backDis * 360.0 / 200.0 / 3.0;
    double moveDegree = targetDis * 360.0 / 200.0 / 3.0;

    // ========== ถอยออกจากเสา ==========
    SetVel_DtLeft_DtRight(15, 15);

    DT_Left.spinFor(reverse, backDegree, deg, false);
    DT_Right.spinFor(reverse, backDegree, deg, true);

    DriveTrainStop_SetStop(brake);

    wait(50, msec);

    // ========== เลี้ยวไปหา BB ==========
    TurnLeft_h_v_m(targetHeading, 20, 2);

    wait(50, msec);

    // ========== เดินไปเก็บ BB ==========
    SetVel_DtLeft_DtRight(70, 70);

    DT_Left.spinFor(forward, moveDegree, deg, false);
    DT_Right.spinFor(forward, moveDegree, deg, true);

    DriveTrainStop_SetStop(brake);
    hand.extend(cylinder1);
    DriveTrainStop_SetStop(brake);
    // IntakeBeanBag();
    intake_Now = true;
    wait(100, msec);
    TurnRight_h_v_m(294, 40, 2);
    SetVel_DtLeft_DtRight(84, 80);
    DT_Left.spin(reverse);
    DT_Right.spin(reverse);
    wait(1100, msec);
    SetVel_DtLeft_DtRight(40, 100);
    DT_Left.spin(reverse);
    DT_Right.spin(reverse);
    wait(500, msec);
    DT_Right.setStopping(hold);
    DT_Right.spin(reverse);
    wait(500, msec);
    Shoot();
    // // ===== start 2nd Beanbag L3
    SetVel_DtLeft_DtRight(50, 50);
    DT_Left.spin(reverse);
    DT_Right.spin(forward);
    wait(100, msec);
    SetVel_DtLeft_DtRight(70, 70);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(575, msec);
    DriveTrainStop_SetStop(coast);
    // IntakeBeanBag();
    intake_Now = true;
    wait(100, msec);
    DriveTrainStop_SetStop(brake);
    SetVel_DtLeft_DtRight(70, 70);
    DT_Left.spin(forward);
    DT_Right.spin(reverse);
    wait(200, msec);
    DriveTrainStop_SetStop(brake);
    wait(250, msec);
    Shoot();
    // ======= start L3 ลูก 3
    SetVel_DtLeft_DtRight(50, 50);
    DT_Left.spin(reverse);
    DT_Right.spin(forward);
    wait(100, msec);
    SetVel_DtLeft_DtRight(80, 80);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(880, msec);
    DriveTrainStop_SetStop(coast);
    // IntakeBeanBag();
    intake_Now = true;
    wait(100, msec);
    DriveTrainStop_SetStop(brake);
    SetVel_DtLeft_DtRight(70, 70);
    DT_Left.spin(forward);
    DT_Right.spin(reverse);
    wait(200, msec);
    Shoot();
    wait(100, msec);
    //==================
    Auto_shot();
    //==================
    DriveTrainStop_SetStop(brake);
    SetVel_DtLeft_DtRight(100, 100);
    DT_Right.spin(forward);
    DT_Left.spin(reverse);
    wait(100, msec);
    SetVel_DtLeft_DtRight(80, 100);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(300, msec);
    SetVel_DtLeft_DtRight(100, 100);
    while (distanceBack.objectDistance(mm) > 200)
    {
        DT_Left.spin(forward);
        DT_Right.spin(forward);
        wait(5, msec);
    }
    SetTorque_DtLeft_DtRight(40, 40);
    SetVel_DtLeft_DtRight(40, 40);
    while (distanceBack.objectDistance(mm) > 170)
    {
        DT_Left.spin(forward);
        DT_Right.spin(forward);
        wait(5, msec);
    }
    SetTorque_DtLeft_DtRight(100, 100);
    DriveTrainStop_SetStop(brake);
    TurnRight_h_v_m(345, 40, 4);
    wait(100, msec);
    Forward_Reverse(forward, 270, 80, 80);
    DriveTrainStop_SetStop(coast);
    wait(100, msec);
    // IntakeBeanBag();
    intake_Now = true;
    DriveTrainStop_SetStop(brake);
    wait(100, msec);
    SetVel_DtLeft_DtRight(80, 40);
    DT_Left.spin(reverse);
    DT_Right.spin(reverse);
    wait(820, msec);
    DriveTrainStop_SetStop(brake);
    Shoot();
}