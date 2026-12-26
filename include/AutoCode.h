#pragma once

int getReload();
int getIntake();
int HeadNow();

double CalculateDistance(double heading);

// int speedlimit();
void MoveToRedLine(double heading, double velocity);
void Auto_runting();
void CalibrateInertial();
extern double headNow;
extern bool reload_Now, intake_Now;