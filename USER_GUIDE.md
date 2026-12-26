# Autonomous 2WD Robot Car with Gas Alarm - User Guide

**Student:** Rahaf al Natsheh  
**Course:** Microprocessor and Interfacing Lab  
**Platform:** Arduino UNO R3 / Autodesk TinkerCAD

## Open the project

- [Open TinkerCAD simulation](https://www.tinkercad.com/things/5CNDJyNT4iC-autonomous-2wd-robot-gas-alarm/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard%2Fdesigns%2Fall&sharecode=PrxrH2tJcaxTPc5DD1Cs9-Zw9RusO1MPKJpRlcxf2XI)
- [GitHub project](https://github.com/qasmwhf-wq/Autonomous-2WD-Robot-Gas-Alarm)
- [Download the PDF user guide](Documentation/RobotLab_User_Guide.pdf)
- [Final project report and flowcharts](Documentation/RobotLab_Final_Project_Report.pdf)
- [Arduino source code](Code/RobotLab_Final_675_Unified_Status/RobotLab_Final_675_Unified_Status.ino)
- [Circuit overview](Circuit_Design/Circuit_Overview.png)
- [Circuit schematic PDF](Circuit_Design/Magnificent%20Amberis.pdf)

> The TinkerCAD link is the owner-supplied invitation link; sign-in or sharing permissions may be required. Do not edit the original design without permission.

## 1. Start the simulation

1. Open the shared TinkerCAD circuit. Sign in if required; use a copy if you intend to modify the design.
2. Stop simulation before changing the mode constants. In normal operation, set GAS_SENSOR_TEST_MODE = false and DISTANCE_CALIBRATION_MODE = false.
3. Start simulation. Close the motor-power slide switch and move the smoke cloud away until Gas Status is NORMAL and Buzzer is OFF.
4. Select an ultrasonic sensor and drag its target marker to the desired distance. Set the front, right and left distances independently.
5. Open Serial Monitor. Observe Last Decision, Robot Movement, Gas Status, Buzzer and Last Turn. Use the test matrix to reproduce the intended behavior.

## 2. Controller settings

| Parameter | Value |
| --- | --- |
| Safe clearance | 45 cm; equality is clear |
| Gas alarm | ADC > 675; normal at ADC <= 675 |
| Gas sampling | 20 ms target interval; forced check before a new movement decision |
| Status report | 10 s periodic in latest supplied sketch; important events can print sooner |
| Turn commands | 90 degrees: 346 ms; 180 degrees: 692 ms (approximate) |
| Serial Monitor | 115200 baud |
| Buzzer | 850 Hz |
| Motor switch | 9 V motor supply only; D12 is unused |

**Navigation rule:** Gas alarm has highest priority. With normal gas, read front first. If front is clear, drive forward. Otherwise stop and read right. If right is clear, turn right. Read left only if right is blocked; turn left if clear, otherwise perform a timed 180-degree turn. Invalid required echoes cause a stop.

## 3. Wire color coding

Recommended final legend; use the same colors consistently in the simulator. Recolor wires only; never change pin assignments merely to match a color.

| Color | Hex swatch | Function |
| --- | --- | --- |
| Red | #D93635 | 5 V logic supply and sensor VCC |
| Black | #1C2530 | Common ground (GND), including battery negative |
| Orange | #E87517 | Switched 9 V motor supply (battery positive) |
| Yellow | #D5AA08 | Ultrasonic TRIG signals |
| Blue | #2563B8 | Ultrasonic ECHO signals |
| Green | #16864E | Left motor control signals |
| Purple | #8650BE | Right motor control signals |
| Brown | #855325 | Analog gas-sensor signal (A0) |
| Pink | #D34C8E | Buzzer control signal (D13) |
| Gray | #7C8794 | L293D motor outputs; polarity reverses |

### Power supply connections

| From | To | Wire color |
| --- | --- | --- |
| Arduino 5V | Breadboard +5 V rail; all HC-SR04 VCC | Red |
| Arduino GND | Breadboard common ground; all HC-SR04 GND | Black |
| 5 V rail | L293D pins 1, 9 (EN) and 16 (VCC1) | Red |
| Common GND | L293D pins 4, 5, 12, 13 | Black |
| Battery + (9 V) | Slide switch common terminal | Orange |
| Slide switch output | L293D pin 8 (VCC2) | Orange |
| Battery - | Common GND | Black |

The 5 V logic rail and 9 V motor rail are separate. All grounds are common. Do not connect battery positive to the Arduino 5 V rail.

### Ultrasonic sensors

| Sensor | TRIG (yellow) | ECHO (blue) |
| --- | --- | --- |
| Front | D2 -> TRIG | D3 <- ECHO |
| Left | D4 -> TRIG | D5 <- ECHO |
| Right | D6 -> TRIG | D7 <- ECHO |

All VCC wires are red; all GND wires are black.

### Motor driver and control

| Arduino / driver | Driver pin / destination | Function | Color |
| --- | --- | --- | --- |
| D10 | 10 (3A) | LEFT_IN1 | Green |
| D11 | 15 (4A) | LEFT_IN2 | Green |
| D8 | 2 (1A) | RIGHT_IN1 | Purple |
| D9 | 7 (2A) | RIGHT_IN2 | Purple |
| L293D pins 11, 14 | Left DC motor | Two motor terminals | Gray |
| L293D pins 3, 6 | Right DC motor | Two motor terminals | Gray |

Pin labels follow the latest supplied sketch (D10/D11 = LEFT; D8/D9 = RIGHT). Earlier snapshots used the opposite symbolic names; confirm the actual motor labels and turn directions against the installed sketch. Do not rewire based only on an older screenshot. Motor terminals connect to the L293D outputs, not Arduino pins.

### Gas sensor and buzzer

| Connection | Destination | Color |
| --- | --- | --- |
| Gas sensing electrode A side | 5 V rail | Red |
| Gas heater H terminals | One to 5 V, other to GND | Red / Black |
| Gas sensing electrode B side | A0 and 10 kΩ load resistor node | Brown |
| Other end of 10 kΩ resistor | Common GND | Black |
| Buzzer + | Arduino D13 (850 Hz tone) | Pink |
| Buzzer - | Common GND | Black |

The 10 kΩ resistor is the load resistor between the A0 sensing node and GND. Follow the actual six-pin gas sensor labels (A/B/H); the table is not a pinout for a different gas-sensor module.

## 4. Five calibration screenshots

The [Calibration](Calibration/) folder contains these five images. They establish the sensor measurement behavior, not robot motion. With smoke away, set the distance calibration flag to true, leave the gas-only flag false, and restart. Restore both flags to false after calibration.

| ID | Screenshot | Meaning |
| --- | --- | --- |
| C01 | [01_Distance_CAL_Mode_Enabled.png](Calibration/01_Distance_CAL_Mode_Enabled.png) | Calibration enabled; gas-only mode disabled. Motors remain stopped. |
| C02 | [02_Distance_CAL_80_80_80.png](Calibration/02_Distance_CAL_80_80_80.png) | All three readings near 80 cm; checks clear distances. |
| C03 | [03_Distance_CAL_20_20_20.png](Calibration/03_Distance_CAL_20_20_20.png) | All three readings near 20 cm; checks blocked distances. |
| C04 | [04_Distance_CAL_44_45_46.png](Calibration/04_Distance_CAL_44_45_46.png) | Front 44, right 45, left 46 cm; verifies the threshold region. |
| C05 | [05_Autonomous_Mode_Enabled.png](Calibration/05_Autonomous_Mode_Enabled.png) | Both test modes false; the program returns to autonomous operation. |

## 5. Thirteen main functional screenshots

Set both test modes to false. All distances in the next table are example targets in **front / right / left (cm)** order. Keep gas normal for T01-T12. At the threshold, adjust until the actual reported distance matches the test. For T13, raise the ADC above 675 after forward movement begins.

| ID / screenshot | Test | F / R / L (cm) | Expected observation |
| --- | --- | --- | --- |
| [T01](Test_Results/T01_Forward_All_Clear.png) | All paths clear | 80 / 80 / 80 | FORWARD; R/L NOT READ |
| [T02](Test_Results/T02_Forward_Left_Blocked.png) | Left blocked | 80 / 80 / 20 | FORWARD; R/L NOT READ |
| [T03](Test_Results/T03_Forward_Right_Blocked.png) | Right blocked | 80 / 20 / 80 | FORWARD; R/L NOT READ |
| [T04](Test_Results/T04_Forward_Sides_Blocked.png) | Both sides blocked | 80 / 20 / 20 | FORWARD; R/L NOT READ |
| [T05](Test_Results/T05_Right_Priority.png) | Front blocked; both sides clear | 20 / 80 / 80 | RIGHT 90; L NOT READ |
| [T06](Test_Results/T06_Right_Only_Clear.png) | Only right clear | 20 / 80 / 20 | RIGHT 90; L NOT READ |
| [T07](Test_Results/T07_Left_Only_Clear.png) | Only left clear | 20 / 20 / 80 | LEFT 90 |
| [T08](Test_Results/T08_U_Turn.png) | All paths blocked | 20 / 20 / 20 | ROTATE 180 |
| [T09](Test_Results/T09_Front_45cm.png) | Front boundary | 45 / 80 / 80 | FORWARD at 45 cm |
| [T10](Test_Results/T10_Front_44cm.png) | Front below boundary | 44 / 80 / 80 | RIGHT 90 at 44 cm |
| [T11](Test_Results/T11_Right_45cm.png) | Right boundary | 20 / 45 / 80 | RIGHT 90 at 45 cm |
| [T12](Test_Results/T12_Left_45cm.png) | Left boundary | 20 / 20 / 45 | LEFT 90 at 45 cm |
| [T13](Test_Results/T13_Gas_Alarm_Forward.png) | Gas alarm while driving | 80 / 80 / 80 | ALERT; STOPPED; buzzer ON |

## 6. Five additional safety and recovery screenshots

The previously reviewed repository contains 18 functional screenshots in total: the 13 main tests above plus the five below.

| ID / screenshot | Test | F / R / L (cm) | Expected observation |
| --- | --- | --- | --- |
| [T14](Test_Results/T14_Gas_Interrupt_Right..png) | Right turn interrupted | 20 / 80 / 80 | Raise ADC above 675 during RIGHT 90; motors stop and turn is cancelled. |
| [T15](Test_Results/T15_Gas_Interrupt_Left.png) | Left turn interrupted | 20 / 20 / 80 | Raise ADC above 675 during LEFT 90; motors stop and turn is cancelled. |
| [T16](Test_Results/T16_Gas_Interrupt_180.png) | U-turn interrupted | 20 / 20 / 20 | Raise ADC above 675 during ROTATE 180; motors stop and turn is cancelled. |
| [T17](Test_Results/T17_Gas_Recovery.png) | Gas recovery | 80 / 80 / 80 | Lower ADC to 675 or below; buzzer stops, fresh scan precedes resumed navigation. |
| [T18](Test_Results/T18_Switch_Off.png) | Motor supply switched off | 80 / 80 / 80 | Open switch; motors stop physically. Arduino and Serial Monitor remain powered. |

For T14-T16, trigger gas while a timed turn is active. The turn is short, so repeat the turn scenario if necessary. Verify a GAS ALARM event, Robot Movement: STOPPED and Last Turn: TURN CANCELLED. On T17, remove smoke and allow a new scan. On T18, check actual motor RPM, not just the motion command.

## 7. Troubleshooting

| Observation | Explanation / action |
| --- | --- |
| NOT READ | The path was not needed in the latest completed scan, or no scan has been completed yet. Gas alarm inhibits navigation scans; this is not an echo fault. |
| INVALID | No echo returned before the timeout. Check TRIG/ECHO, supply and target position. The controller stops on an invalid required reading. |
| ALERT at startup | Move smoke away until ADC <= 675. Do not increase the threshold merely to force motion. |
| Turn appears to stop briefly | Timed turn completion stops the motors and triggers a fresh scan. Last Decision records the previous decision; timing is approximate, not encoder feedback. |
| Switch OFF but FORWARD displayed | The switch cuts only the motor rail; Arduino cannot detect the switch. Check both motor RPM indicators instead. |
| Reading is 43 instead of 44 cm | Adjust the target until the measured value, not only the marker, matches the boundary test. |

## 8. Submission and demonstration notes

- The five calibration images and T01-T18 are the evidence index; the matrix describes expected observations, not a new verification of the simulator. The previous review flagged T02 and T10 for more accurate re-capture.
- Match the latest tested sketch, circuit overview, schematic and guide before submission. The labels and timing above reflect the latest supplied sketch, whose status interval is 10 seconds; an earlier repository snapshot used 3 seconds and reversed symbolic motor labels.
- Timed turns represent approximate rotation in simulation; there is no encoder or physical angle measurement. The ADC threshold is calibrated for the TinkerCAD demonstration, not a certified gas concentration limit.
- Confirm the shared invitation link opens for the instructor and that the instructor has the intended permissions.

