#include "vex.h"
#include "RobotConfig.h"
#include "Drive.h"
#include "FiringUnit.h"
#include "L4_Action.h"
#include "Intake.h"
#include "ComboCode.h"
#include "AutoCode.h"

using namespace vex;

int countBB = 0;
int countturn = 0;
int MaxWait = 29;
double disShoot = 594;
double MAX_JUMP = 36;
// double L4waittime = 0; //v7
bool press = false;
bool AutoShootRuning = false;
bool speedlimitOn = false;
bool R_upRuning = false;
bool GoToAutoShoot = false;
bool intake_uplaw = false;
bool firstAutoshoot = false;
bool TurnRightNow = false;

void IntakeBeanBag()
{
    Brain.resetTimer();
    intake_Now = true;
    speedlimitOn = false;
    intake_uplaw = true;
}

void Intake_L4()
{
    if (!press)
    {
        Brain.resetTimer();
        Drive = false;
        wait(0.1, sec);
        DriveTrainStop_SetStop(brake);
        SetVel_DtLeft_DtRight(50, 50);
        DT_Left.spinFor(forward, 70, degrees, false);
        DT_Right.spinFor(forward, 70, degrees, false);
        wait(0.35, sec);
        Drive = true;
        Grab_Action();
        wait(0.2, sec);
        Intake_up();
        Intake.setStopping(coast);
        Intake.stop();
    }
}

void Start_game()
{
    Brain.resetTimer();
    Drive = false;
    Intake.setStopping(coast);
    Intake.stop();
    
    DriveTrainStop_SetStop(brake);
    // Intake.setVelocity(127, percent);         // v7
    // Intake.setMaxTorque(100, percent);        // v7
    // Intake.spinFor(forward, 300, deg, false); // v7
    // แบบที่ 1 ----------------- v6
    SetVel_DtLeft_DtRight(10, 100);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(0.46, sec);
    // DriveTrainStop_SetStop(brake);
    // wait(0.2, sec);
    SetVel_DtLeft_DtRight(70, 30);
    DT_Left.spin(forward);
    DT_Right.spin(forward);
    wait(0.2, sec);

    // แบบที่ 2-----------------v7
    // DriveTrainStop_SetStop(brake);
    // SetVel_DtLeft_DtRight(10, 60);
    // DT_Left.spin(forward);
    // DT_Right.spin(forward);
    // wait(0.33, sec);
    // SetVel_DtLeft_DtRight(50, 45);
    // DT_Left.spin(forward);
    // DT_Right.spin(forward);
    // --------------------------
    while (DT_Left.velocity(pct) > 5 && DT_Right.velocity(pct) > 5)
    {
        /* code */
        wait(20, msec);
    }
    wait(50, msec);
    // start
    // DT_Left.stop();
    // DT_Right.stop();
    // L4_Combo();
    Intake_action_now = true;
    wait(0.1, sec);
    intake_Now = true;
    wait(0.2, sec);
    L4_up();
    // wait(0.35, sec); // 0.6 sec
    // dumme.extend(cylinder1);
    // v6
    wait(0.4, sec);
    dumme.extend(cylinder1);
    wait(0.2, sec);
    dumme.retract(cylinder1);
    // v7
    // wait(0.7, sec);
    // dumme.extend(cylinder1);
    // wait(0.4, sec);
    // dumme.retract(cylinder1);
    //
    SetVel_DtLeft_DtRight(100, 100);
    DT_Left.spinFor(reverse, 100, degrees, false);
    Intake_action_now = true;
    L4_down();
    // dumme.retract(cylinder1);
    intake_Now = true;
    DT_Right.spinFor(reverse, 100, degrees, true);
    SetVel_DtLeft_DtRight(100, 100);
    DT_Left.spinFor(forward, 50, degrees, false);
    DT_Right.spinFor(reverse, 50, degrees, true);
    hand.pumpOn();
    Drive = true;
}

void L4_Combo()
{
    Brain.resetTimer();
    Drive = false;
    Intake.setStopping(coast);
    Intake.stop();
    Intake_action_now = true;
    DriveTrainStop_SetStop(hold);
    // wait(0.1, sec);
    SetVel_DtLeft_DtRight(100, 100);
    DT_Left.spinFor(forward, 500, degrees, false);
    DT_Right.spinFor(forward, 500, degrees, false);
    // wait(0.15, sec);
    intake_Now = true;
    // Intake_down();
    wait(0.4, sec);
    L4_up();
    wait(0.5, sec); //v6
    // wait(0.6 + L4waittime, sec); // v7
    // L4waittime += 0.2; //v7
    dumme.extend(cylinder1);
    wait(0.2, sec); //v6
    // wait(0.2, sec); // v7
    dumme.retract(cylinder1);//v6
    SetVel_DtLeft_DtRight(100, 100);
    DT_Left.spinFor(reverse, 220, degrees, false);
    Intake_action_now = true;
    // dumme.retract(cylinder1); // v7
    L4_down();
    intake_Now = true;
    DT_Right.spinFor(reverse, 220, degrees, true);
    DriveTrainStop_SetStop(coast);
    wait(0.1, sec);
    Drive = true;
}

// ==================================================
// SHOOT HELPER FUNCTIONS
// ==================================================

static void ShootDrive(double leftSpeed, double rightSpeed,
                       vex::directionType leftDir,
                       vex::directionType rightDir)
{
    SetVel_DtLeft_DtRight(leftSpeed, rightSpeed);

    DT_Left.spin(leftDir);
    DT_Right.spin(rightDir);
}

static double ShootSmoothSpeed(double distance,
                               double startDis, double stopDis,
                               double minSpeed, double maxSpeed)
{
    double t = (distance - stopDis) / (startDis - stopDis);

    if (t > 1.0)
        t = 1.0;
    if (t < 0.0)
        t = 0.0;

    double smooth = t * t * (3.0 - 2.0 * t);

    return minSpeed + (maxSpeed - minSpeed) * smooth;
}

void Shoot()
{
    // ==================================================
    // [1] INITIALIZE
    // ==================================================
    if (R_upRuning || AutoShootRuning)
        return;

    R_upRuning = true;

    LED.setColor(yellow);
    Brain.resetTimer();
    speedlimitOn = true;

    const bool autoIntake = !intake_uplaw;

    bool shootnow = false;
    bool shootSmooth = false;

    // ==================================================
    // [2] INTAKE DETECTION
    // ==================================================
    if (autoIntake)
    {
        LED.setColor(blue);

        const double startDis = 355.0;
        const double stopDis = 189;

        const double originalMaxspeed = Maxspeed;
        const double minSpeed = originalMaxspeed * 0.11;

        while (true)
        {
            double dis = distanceBack.objectDistance(mm);

            if (dis <= stopDis)
                break;

            Maxspeed = ShootSmoothSpeed(
                dis, startDis, stopDis,
                minSpeed, originalMaxspeed);

            wait(5, msec);
        }

        LED.setColor(red);
        Drive = false;

        wait(75, msec);

        SetTorque_DtLeft_DtRight(5, 5);
        DriveTrainStop_SetStop(brake);
        Maxspeed = originalMaxspeed;

        hand.extend(cylinder2);
        IntakeBeanBag();
    }

    intake_uplaw = false;
    Drive = false;

    // ==================================================
    // [3] FRONT DISTANCE CHECK
    // ==================================================
    if (!autoIntake)
    {
        DriveTrainStop_SetStop(coast);

        SetVel_DtLeft_DtRight(5, 5);
        SetTorque_DtLeft_DtRight(5, 5);

        DT_Left.spin(reverse);
        DT_Right.spin(reverse);

        wait(50, msec);
    }

    const double frontDis = distanceFront.objectDistance(mm);

    // ==================================================
    // [4] CLOSE / SMOOTH / NORMAL APPROACH
    // ==================================================

    // Close Approach
    if (frontDis <= 140)
    {
        SetTorque_DtLeft_DtRight(50, 50);
        ShootDrive(100, 100, reverse, reverse);

        wait(200, msec);

        shootnow = true;
    }

    // Smooth Approach
    else if (frontDis < 450)
    {
        const double startDis = 450.0;
        const double stopDis = 32.0;

        const double minSpeed = 15.0;
        const double maxSpeed = 100.0;

        SetTorque_DtLeft_DtRight(100, 100);
        ShootDrive(100, 100, forward, reverse);

        wait(50, msec);

        DriveTrainStop_SetStop(coast);

        while (true)
        {
            double dis = distanceFront.objectDistance(mm);

            if (dis <= stopDis)
                break;

            double speed = ShootSmoothSpeed(
                dis, startDis, stopDis,
                minSpeed, maxSpeed);

            ShootDrive(speed, speed, reverse, reverse);

            wait(10, msec);
        }

        shootSmooth = true;
    }

    // Normal Approach
    else
    {
        SetTorque_DtLeft_DtRight(100, 100);

        ShootDrive(autoIntake ? 30 : 127,
                   127, reverse, reverse);

        wait(150, msec);

        if (autoIntake)
            ShootDrive(100, 127, reverse, reverse);

        while (distanceFront.objectDistance(mm) >= 255)
            wait(5, msec);

        DriveTrainStop_SetStop(hold);
    }

    // ==================================================
    // [5] WALL ALIGNMENT
    // ==================================================
    DriveTrainStop_SetStop(coast);

    if (!shootnow && !shootSmooth)
        wait(50, msec);

    SetTorque_DtLeft_DtRight(15, 15);
    ShootDrive(40, 60, reverse, reverse);

    if (!shootnow)
    {
        wait(50, msec);
        SetTorque_DtLeft_DtRight(20, 20);

        wait(50, msec);
    }

    SetTorque_DtLeft_DtRight(30, 30);

    if (!shootnow)
        wait(50, msec);

    // ==================================================
    // [6] STOP DETECTION
    // ==================================================
    const double stopSpeed = 5.0;
    const int timeout = shootnow ? 50 : 230;

    int stableTime = 0;

    for (int elapsed = 0; elapsed < timeout; elapsed += 5)
    {
        double leftVel = fabs(DT_Left.velocity(percent));
        double rightVel = fabs(DT_Right.velocity(percent));

        stableTime = (leftVel <= stopSpeed &&
                      rightVel <= stopSpeed)
                         ? stableTime + 5
                         : 0;

        if (stableTime >= 25)
            break;

        wait(5, msec);
    }

    // ==================================================
    // [7] FIRE
    // ==================================================
    FiringUnit.spin(forward);
    wait(150, msec);

    // ==================================================
    // [8] EXIT
    // ==================================================
    SetVel_DtLeft_DtRight(100, 100);
    SetTorque_DtLeft_DtRight(100, 100);

    reload_Now = true;

    DT_Left.spin(forward);
    DT_Right.spin(forward);

    wait(150, msec);
    DriveTrainStop_SetStop(coast);

    if (countBB >= 2 && !GoToAutoShoot)
    {
        // ShootDrive(0, 100, reverse, forward);
        DT_Right.spinFor(forward, 150, degrees, false);
        DT_Left.spinFor(reverse, 150, degrees, false);
        wait(150, msec);
    }

    // ==================================================
    // [9] AUTO SHOOT
    // ==================================================
    if (GoToAutoShoot)
    {
        R_upRuning = false;
        Auto_shot();
        GoToAutoShoot = false;
    }

    SetTorque_DtLeft_DtRight(100, 100);
    // ==================================================
    // [10] RESET
    // ==================================================
    countBB++;

    Drive = true;
    Intake_Already_done = false;
    R_upRuning = false;
    speedlimitOn = false;

    LED.setColor(green);
}

// void Auto_shot()
// {
//     // ==================================================
//     // [1] INITIALIZE : เตรียมระบบ Auto Shoot
//     // ==================================================
//     Brain.resetTimer();
//     // press = false;
//     // ตรวจสอบว่า Shoot หลักกำลังทำงานอยู่หรือไม่
//     if (R_upRuning)
//     {
//         // แจ้งว่าต้องการเรียก Auto Shoot
//         // แต่ยังไม่เริ่มทำงานทันที
//         GoToAutoShoot = true;

//         LED.setColor(red);
//     }

//     // ==================================================
//     // [2] START AUTO SHOOT : เริ่มระบบยิงอัตโนมัติ
//     // ==================================================
//     else
//     {
//         // ปิดการควบคุม Drive จากระบบหลัก
//         Drive = false;

//         // แจ้งสถานะว่า Auto Shoot กำลังทำงาน
//         AutoShootRuning = true;

//         // เปิดสถานะการทำงานของ Intake
//         Intake_action_now = true;
//         intake_Now = true;

//         wait(0.1, sec);

//         // ปิดความต้องการให้ระบบอื่นควบคุมการเคลื่อนที่
//         I_want_to_drive = false;

//         LED.setColor(red);

//         // ==================================================
//         // [3] AUTO SHOOT LOOP : วนทำงาน Auto Shoot
//         // ==================================================
//         while (true)
//         {
//             // ตัวนับจำนวนครั้งที่ตรวจพบระยะ Intake
//             int count = 0;

//             // กำหนด Torque ของมอเตอร์ขับเคลื่อน
//             DT_Left.setMaxTorque(100, pct);
//             DT_Right.setMaxTorque(100, pct);

//             // ==================================================
//             // [4] MOVEMENT & POSITIONING : จัดตำแหน่งหุ่นยนต์
//             // ==================================================

//             // ----------------------------------------------
//             // กรณีการเคลื่อนที่ครั้งแรก
//             // ----------------------------------------------
//             if (!firstAutoshoot)
//             {
//                 SetVel_DtLeft_DtRight(5.0, 100.0);

//                 DT_Left.spin(forward);
//                 DT_Right.spin(forward);

//                 wait(0.15, sec);
//             }

//             // ----------------------------------------------
//             // กรณีการเคลื่อนที่ครั้งถัดไป
//             // ----------------------------------------------
//             else
//             {
//                 // หมุนปรับทิศทาง
//                 SetVel_DtLeft_DtRight(100.0, 100.0);

//                 DT_Left.spin(reverse);
//                 DT_Right.spin(forward);

//                 wait(0.1, sec);

//                 // เคลื่อนที่ไปข้างหน้า
//                 SetVel_DtLeft_DtRight(5.0, 100.0);

//                 DT_Left.spin(forward);
//                 DT_Right.spin(forward);

//                 wait(0.18, sec);
//             }

//             // เปลี่ยนสถานะหลังจากเคลื่อนที่ครั้งแรก
//             firstAutoshoot = true;

//             // ==================================================
//             // [5] INTAKE DETECTION : ตรวจจับระยะรับลูกบอล
//             // ==================================================

//             // กำหนดความเร็วสำหรับการเคลื่อนที่เข้าหาจุดรับลูก
//             SetVel_DtLeft_DtRight(80.0, 80.0);

//             DT_Left.spin(forward);
//             DT_Right.spin(forward);

//             LED.setColor(red);

//             // รอจนกว่า Distance Back จะตรวจพบระยะ 180 mm
//             while (true)
//             {
//                 // if (distanceBack.objectDistance(mm) <= 183)
//                 if (distanceBack.objectDistance(mm) <= 185)
//                 {
//                     count++;

//                     // ต้องตรวจพบครบ 3 ครั้งจึงออกจาก Loop
//                     if (count == 1)
//                     {
//                         break;
//                     }
//                 }

//                 wait(10, msec);
//             }

//             // ==================================================
//             // [6] INTAKE ACTION : หยุดและรับลูกบอล
//             // ==================================================

//             // หยุดระบบขับเคลื่อนแบบ Coast
//             DriveTrainStop_SetStop(coast);
//             // SetVel_DtLeft_DtRight(5.0, 5.0);

//             // DT_Left.spin(forward);
//             // DT_Right.spin(forward);

//             // wait(0.048, sec);

//             // ตั้งค่ามอเตอร์ Intake
//             Intake.setVelocity(127, percent);
//             Intake.setMaxTorque(100, percent);

//             // เริ่มรับลูก
//             Intake.spin(forward);
//             // press = false;

//             IntakeBeanBag();

//             // รอให้ระบบ Intake ทำงาน
//             wait(350, msec);

//             // ==================================================
//             // [7] GO TO SHOOT POSITION : เข้าตำแหน่งยิง
//             // ==================================================

//             // เคลื่อนที่ด้วยความเร็วต่ำ
//             SetVel_DtLeft_DtRight(20.0, 30.0);

//             DT_Left.spin(reverse);
//             DT_Right.spin(reverse);

//             wait(200, msec);

//             // เพิ่มความเร็วเพื่อเคลื่อนที่ต่อ
//             SetVel_DtLeft_DtRight(60.0, 70.0);

//             DT_Left.spin(reverse);
//             DT_Right.spin(reverse);

//             // ==================================================
//             // [8] SHOOT DISTANCE DETECTION : ตรวจจับระยะยิง
//             // ==================================================

//             int i = 0;
//             int disOK = 0;

//             double lastDis = 0;

//             // รอจนกว่าจะพบระยะที่ต้องการ หรือครบ MaxWait
//             while (i <= MaxWait)
//             {
//                 double dis = distanceBack.objectDistance(mm);

//                 int disInt = dis;
//                 int diff = dis - lastDis;

//                 // แสดงระยะบน Brain Screen
//                 Brain.Screen.clearLine(3, 1);
//                 Brain.Screen.setCursor(3, 1);

//                 Brain.Screen.print("Dis: %.2f", dis);

//                 // ------------------------------------------
//                 // ตรวจสอบระยะและการเปลี่ยนแปลงของระยะ
//                 // ------------------------------------------
//                 if (dis >= disShoot &&
//                     diff < MAX_JUMP)
//                 {
//                     disOK++;
//                 }
//                 else
//                 {
//                     disOK = 0;
//                 }

//                 // แสดงข้อมูล Debug
//                 printf(
//                     "\n%d | Dis = %d | Diff = %d | OK = %d",
//                     i,
//                     disInt,
//                     diff,
//                     disOK);

//                 // เก็บค่าระยะล่าสุด
//                 lastDis = dis;

//                 i += 1;

//                 // ------------------------------------------
//                 // เงื่อนไขออกจากการตรวจจับระยะ
//                 // ------------------------------------------
//                 if (disOK == 1)
//                 {
//                     if (i > 28)
//                     {
//                         break;
//                     }
//                 }

//                 wait(20, msec);
//             }

//             // ==================================================
//             // [9] SHOOT DISTANCE DEBUG : แสดงผลระยะสุดท้าย
//             // ==================================================

//             printf("\n ============== End =================");

//             Brain.Screen.clearLine(3, 1);
//             Brain.Screen.setCursor(3, 1);

//             Brain.Screen.print(
//                 "Dis: %.2f",
//                 distanceBack.objectDistance(mm));

//             int exit = distanceBack.objectDistance(mm);

//             printf("\n%d", exit);

//             // ==================================================
//             // [10] FIRE : สั่งยิง
//             // ==================================================

//             FiringUnit.setStopping(coast);
//             FiringUnit.stop();

//             FiringUnit.spin(forward);

//             wait(0.2, seconds);

//             // ==================================================
//             // [11] RELOAD : แจ้งสถานะการ Reload
//             // ==================================================

//             reload_Now = true;

//             // ==================================================
//             // [12] STOP : หยุดระบบขับเคลื่อนหลังยิง
//             // ==================================================

//             DriveTrainStop_SetStop(brake);

//             // wait(0.3, sec);

//             // ==================================================
//             // [13] EXIT CONDITION : ตรวจสอบเงื่อนไขออกจาก Loop
//             // ==================================================

//             // ถ้าระบบภายนอกต้องการให้หุ่นยนต์กลับไปขับเคลื่อน
//             // ให้ออกจาก Auto Shoot Loop
//             if (I_want_to_drive)
//             {
//                 break;
//             }
//         }

//         // ==================================================
//         // [14] RESET : คืนสถานะหลังจบ Auto Shoot
//         // ==================================================

//         LED.setColor(green);

//         AutoShootRuning = false;

//         if (TurnRightNow)
//         {
//             Drive = false;
//             TurnRight();
//         }

//         Drive = true;
//     }
// }

void Auto_shot()
{
    // ==================================================
    // [1] INITIALIZE : เตรียมระบบ Auto Shoot
    // ==================================================
    Brain.resetTimer();
    // press = false;
    // ตรวจสอบว่า Shoot หลักกำลังทำงานอยู่หรือไม่
    if (R_upRuning)
    {
        // แจ้งว่าต้องการเรียก Auto Shoot
        // แต่ยังไม่เริ่มทำงานทันที
        GoToAutoShoot = true;

        LED.setColor(red);
    }

    // ==================================================
    // [2] START AUTO SHOOT : เริ่มระบบยิงอัตโนมัติ
    // ==================================================
    else
    {
        // ปิดการควบคุม Drive จากระบบหลัก
        Drive = false;

        // แจ้งสถานะว่า Auto Shoot กำลังทำงาน
        AutoShootRuning = true;

        // เปิดสถานะการทำงานของ Intake
        Intake_action_now = true;
        intake_Now = true;

        wait(0.1, sec);

        // ปิดความต้องการให้ระบบอื่นควบคุมการเคลื่อนที่
        I_want_to_drive = false;

        LED.setColor(red);

        // ==================================================
        // [3] AUTO SHOOT LOOP : วนทำงาน Auto Shoot
        // ==================================================
        while (true)
        {
            // ตัวนับจำนวนครั้งที่ตรวจพบระยะ Intake
            // int count = 0;

            // กำหนด Torque ของมอเตอร์ขับเคลื่อน
            DT_Left.setMaxTorque(100, pct);
            DT_Right.setMaxTorque(100, pct);

            // ==================================================
            // [4] MOVEMENT & POSITIONING : จัดตำแหน่งหุ่นยนต์
            // ==================================================

            // ----------------------------------------------
            // กรณีการเคลื่อนที่ครั้งแรก
            // ----------------------------------------------
            if (!firstAutoshoot)
            {
                SetVel_DtLeft_DtRight(5.0, 100.0);

                DT_Left.spin(forward);
                DT_Right.spin(forward);

                wait(0.15, sec);
            }

            // ----------------------------------------------
            // กรณีการเคลื่อนที่ครั้งถัดไป
            // ----------------------------------------------
            else
            {
                // หมุนปรับทิศทาง
                SetVel_DtLeft_DtRight(100.0, 100.0);

                DT_Left.spin(reverse);
                DT_Right.spin(forward);

                wait(0.1, sec);

                // เคลื่อนที่ไปข้างหน้า
                SetVel_DtLeft_DtRight(5.0, 100.0);

                DT_Left.spin(forward);
                DT_Right.spin(forward);

                wait(0.18, sec);
            }

            // เปลี่ยนสถานะหลังจากเคลื่อนที่ครั้งแรก
            firstAutoshoot = true;

            // ==================================================
            // [5] SMOOTH INTAKE APPROACH
            // ==================================================
            const double startDis = 355.0;
            const double stopDis = 188.0;

            const double minSpeed = 11.0;
            const double maxSpeed = 80.0;

            SetTorque_DtLeft_DtRight(100, 100);

            int distanceOK = 0;

            while (true)
            {
                double dis = distanceBack.objectDistance(mm);

                if (dis > 0 && dis <= stopDis)
                    distanceOK++;
                else
                    distanceOK = 0;

                if (distanceOK >= 3)
                    break;

                double speed = ShootSmoothSpeed(
                    dis, startDis, stopDis,
                    minSpeed, maxSpeed);

                ShootDrive(speed, speed, forward, forward);

                wait(5, msec);
            }

            // ==================================================
            // [6] INTAKE ACTION
            // ==================================================
            SetTorque_DtLeft_DtRight(5, 5);
            DriveTrainStop_SetStop(brake);

            wait(75, msec);

            hand.extend(cylinder2);

            Intake.setVelocity(127, percent);
            Intake.setMaxTorque(100, percent);

            IntakeBeanBag();

            wait(250, msec);

            // ==================================================
            // [7] GO TO SHOOT POSITION : เข้าตำแหน่งยิง
            // ==================================================

            // เคลื่อนที่ด้วยความเร็วต่ำ
            // SetVel_DtLeft_DtRight(20.0, 30.0);

            // DT_Left.spin(reverse);
            // DT_Right.spin(reverse);
            SetTorque_DtLeft_DtRight(100, 100);
            ShootDrive(20.0, 30.0, forward, reverse);

            wait(200, msec);

            // เพิ่มความเร็วเพื่อเคลื่อนที่ต่อ
            // SetVel_DtLeft_DtRight(60.0, 70.0);

            // DT_Left.spin(reverse);
            // DT_Right.spin(reverse);
            ShootDrive(60.0, 70.0, reverse, reverse);

            // ==================================================
            // [8] SHOOT DISTANCE DETECTION : ตรวจจับระยะยิง
            // ==================================================

            int i = 0;
            int disOK = 0;

            double lastDis = 0;

            // รอจนกว่าจะพบระยะที่ต้องการ หรือครบ MaxWait
            while (i <= MaxWait)
            {
                double dis = distanceBack.objectDistance(mm);

                int disInt = dis;
                int diff = dis - lastDis;

                // แสดงระยะบน Brain Screen
                Brain.Screen.clearLine(3, 1);
                Brain.Screen.setCursor(3, 1);

                Brain.Screen.print("Dis: %.2f", dis);

                // ------------------------------------------
                // ตรวจสอบระยะและการเปลี่ยนแปลงของระยะ
                // ------------------------------------------
                if (dis >= disShoot &&
                    diff < MAX_JUMP)
                {
                    disOK++;
                }
                else
                {
                    disOK = 0;
                }

                // แสดงข้อมูล Debug
                printf(
                    "\n%d | Dis = %d | Diff = %d | OK = %d",
                    i,
                    disInt,
                    diff,
                    disOK);

                // เก็บค่าระยะล่าสุด
                lastDis = dis;

                i += 1;

                // ------------------------------------------
                // เงื่อนไขออกจากการตรวจจับระยะ
                // ------------------------------------------
                if (disOK == 1)
                {
                    if (i > 28)
                    {
                        break;
                    }
                }

                wait(20, msec);
            }

            // ==================================================
            // [10] FIRE : สั่งยิง
            // ==================================================

            FiringUnit.setStopping(coast);
            FiringUnit.stop();

            FiringUnit.spin(forward);

            wait(0.2, seconds);

            // ==================================================
            // [11] RELOAD : แจ้งสถานะการ Reload
            // ==================================================

            reload_Now = true;

            // ==================================================
            // [12] STOP : หยุดระบบขับเคลื่อนหลังยิง
            // ==================================================

            DriveTrainStop_SetStop(brake);

            // wait(0.3, sec);

            // ==================================================
            // [13] EXIT CONDITION : ตรวจสอบเงื่อนไขออกจาก Loop
            // ==================================================

            // ถ้าระบบภายนอกต้องการให้หุ่นยนต์กลับไปขับเคลื่อน
            // ให้ออกจาก Auto Shoot Loop
            if (I_want_to_drive)
            {
                SetTorque_DtLeft_DtRight(100, 100);
                break;
            }
        }

        // ==================================================
        // [14] RESET : คืนสถานะหลังจบ Auto Shoot
        // ==================================================

        LED.setColor(green);
        SetTorque_DtLeft_DtRight(100, 100);
        AutoShootRuning = false;

        if (TurnRightNow)
        {
            Drive = false;
            TurnRight();
        }

        Drive = true;
    }
}

void TurnRight()
{
    // if (!press)
    // {
    //     press = true;
    // countturn = 0;
    if (!I_want_to_drive)
    {
        I_want_to_drive = true;
        TurnRightNow = true;
    }
    else
    {
        Drive = false;
        wait(0.1, sec);
        if (countturn == 0)
        {
            // intake_uplaw = true;
            double turnWait = 0.47 + (MaxWait - 32) * 0.04;
            SetVel_DtLeft_DtRight(100.0, 90.0);
            DT_Left.spin(forward);
            DT_Right.spin(forward);
            wait(turnWait > 0.0 ? turnWait : 0.0, sec);
            SetVel_DtLeft_DtRight(100.0, 5.0);
            DT_Left.spin(forward);
            DT_Right.spin(forward);
            wait(0.35, sec);
            // wait(100000000, sec);
            // SetVel_DtLeft_DtRight(100.0, 100.0);
            // DT_Left.spin(forward);
            // DT_Right.spin(forward);
            // wait(0.9, sec);
            // IntakeBeanBag();
            // SetVel_DtLeft_DtRight(100.0, 5.0);
            // DT_Left.spin(reverse);
            // DT_Right.spin(reverse);
            // wait(0.27, sec);
            // SetVel_DtLeft_DtRight(100.0, 100.0);
            // DT_Left.spin(reverse);
            // DT_Right.spin(reverse);
            // wait(0.6, sec);
            DriveTrainStop_SetStop(brake);
            wait(0.2, sec);
            // press = false;
        }
        else
        {
            // wait(0.15, sec);
            SetVel_DtLeft_DtRight(100.0, 100.0);
            DT_Left.spin(forward);
            DT_Right.spin(reverse);
            wait(0.3, sec);
            DriveTrainStop_SetStop(brake);
            wait(0.1, sec);
            SetVel_DtLeft_DtRight(100.0, 100.0);
            DT_Left.spin(forward);
            DT_Right.spin(forward);
            wait(0.42, sec);
            SetVel_DtLeft_DtRight(100.0, 5.0);
            DT_Left.spin(forward);
            DT_Right.spin(forward);
            wait(0.33, sec);
            DriveTrainStop_SetStop(brake);
            // wait(0.1, sec);
            SetVel_DtLeft_DtRight(100.0, 90.0);
            DT_Left.spin(forward);
            DT_Right.spin(forward);
            wait(0.3, sec);
            // IntakeBeanBag();
            // SetVel_DtLeft_DtRight(100.0, 100.0);
            // DT_Left.spin(reverse);
            // DT_Right.spin(reverse);
            // wait(0.38, sec);
            // SetVel_DtLeft_DtRight(100.0, 5.0);
            // DT_Left.spin(reverse);
            // DT_Right.spin(reverse);
            // wait(0.5, sec);
            // press = false;
        }
        DriveTrainStop_SetStop(brake);
        wait(0.1, sec);
        countturn++;
        Drive = true;
    }
}