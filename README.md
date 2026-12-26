# Autonomous 2WD Robot Car with Gas Alarm



## Microprocessor and Interfacing Lab



An Arduino UNO-based autonomous robot featuring obstacle

avoidance, gas detection, motor control, and an audible alarm.





## TinkerCAD Simulation

[Open TinkerCAD Simulation](https://www.tinkercad.com/things/5CNDJyNT4iC-autonomous-2wd-robot-gas-alarm/editel?returnTo=https://www.tinkercad.com/dashboard/designs/all&sharecode=PrxrH2tJcaxTPc5DD1Cs9-Zw9RusO1MPKJpRlcxf2XI)



## Project Files



* [Arduino Source Code](Code/RobotLab_Final_675_Unified_Status/RobotLab_Final_675_Unified_Status.ino)
* [Circuit Schematic PDF](Circuit_Design/Magnificent%20Amberis.pdf)
* [Circuit Overview](Circuit_Design/Circuit_Overview.png)
* [Sensor Calibration](Calibration/)
* [Functional Test Results](Test_Results/)



## System Specifications



|Parameter|Value|
|-|-|
|Microcontroller|Arduino UNO R3|
|Motor Driver|L293D|
|Distance Sensors|3 x HC-SR04|
|Safe Distance|45 cm|
|Gas Threshold|675 ADC|
|Gas Sampling Interval|20 ms|
|Buzzer Frequency|850 Hz|
|90-Degree Turn Duration|346 ms|
|180-Degree Turn Duration|692 ms|
|Motor Supply|9V Battery|



## Navigation Algorithm



1. Monitor the gas sensor with highest priority.
2. Stop the motors and activate the buzzer during a gas alarm.
3. Move forward when the front path is clear.
4. Check the right sensor when the front path is blocked.
5. Check the left sensor only if the right path is blocked.
6. Perform a 180-degree rotation when all paths are blocked.
7. Resume navigation after the gas level returns to normal.



## Software Architecture



1. Pin Definitions and Constants
2. Motor Control
3. Ultrasonic Sensors
4. Non-Blocking Turns
5. Obstacle Avoidance
6. Gas Alarm
7. Main Program



## Testing and Calibration



The repository contains five calibration screenshots

and eighteen functional test scenario screenshots.



## Code Documentation



All functions include Description, Inputs, and Returns,

with inline comments for important instructions.



## Project Environment



Arduino UNO R3 and Autodesk TinkerCAD Circuits.

## ## Project User Guide

## 

## - [Interactive User Guide](USER_GUIDE.md)

## - [Download User Guide (PDF)](https://raw.githubusercontent.com/qasmwhf-wq/Autonomous-2WD-Robot-Gas-Alarm/main/Documentation/RobotLab_User_Guide.pdf)

## 

## ## Final Project Report

## 

## - [Download Final Project Report (PDF)](https://raw.githubusercontent.com/qasmwhf-wq/Autonomous-2WD-Robot-Gas-Alarm/main/Documentation/RobotLab_Final_Project_Report.pdf)

 ## Robot Algorithm Flowchart The following flowchart illustrates the obstacle avoidance algorithm, gas alarm priority, and motor control logic. ![Robot Flowchart](Documentation/Robot_Flowchart.png)
