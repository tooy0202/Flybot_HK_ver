#pragma once

extern bool Drive, I_want_to_drive;
extern double Maxspeed;

void SetTorque_DtLeft_DtRight(double torqueleft, double torqueright);
void DriveTrainStop_SetStop(vex::brakeType mode);
void SetVel_DtLeft_DtRight(double LeftVel, double RightVel);
int drive();