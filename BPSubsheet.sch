EESchema Schematic File Version 4
EELAYER 30 0
EELAYER END
$Descr A4 11693 8268
encoding utf-8
Sheet 3 3
Title "NPL Backplane"
Date "2016-04-15"
Rev "0.1"
Comp "NPL"
Comment1 "Charles Baynham"
Comment2 ""
Comment3 ""
Comment4 ""
$EndDescr
Text HLabel 1400 3900 1    60   Output ~ 0
-15V
Text HLabel 2000 3900 1    60   Output ~ 0
+15V
Text HLabel 2600 3900 1    60   Output ~ 0
+7V
Text HLabel 3200 3900 1    60   Output ~ 0
USER1
Text Label 4100 3900 1    60   ~ 0
GND6
Text Label 4700 3900 1    60   ~ 0
GND7
Text HLabel 5000 3900 1    60   Output ~ 0
USER3
Text Label 5300 3900 1    60   ~ 0
GND8
$Comp
L Connector:C96ABC U1
U 1 1 56DCAC55
P 5500 4750
F 0 "U1" H 5500 9650 70  0000 C CNN
F 1 "RS 252-210" V 5750 4750 70  0000 C CNN
F 2 "Backplane:96way_DIN_41612" H 5500 4750 60  0001 C CNN
F 3 "" H 5500 4750 60  0000 C CNN
	1    5500 4750
	0    -1   1    0   
$EndComp
NoConn ~ 5500 4450
NoConn ~ 5600 4450
NoConn ~ 5700 4450
NoConn ~ 5800 4450
NoConn ~ 5900 4450
NoConn ~ 6000 4450
NoConn ~ 6100 4450
NoConn ~ 6200 4450
NoConn ~ 6300 4450
NoConn ~ 6400 4450
NoConn ~ 6500 4450
NoConn ~ 6600 4450
Text HLabel 6700 4450 1    60   BiDi ~ 0
21A
Text HLabel 9800 3900 1    60   Output ~ 0
RS_485_GND
Text Notes 5450 4300 0    60   ~ 0
These pins are reserved\nfor future use
Text Notes 7000 4100 0    60   ~ 0
These pins can be used as GPIO between boards. 
Text HLabel 6800 4450 1    60   BiDi ~ 0
21B
Text HLabel 6900 4450 1    60   BiDi ~ 0
21C
Text HLabel 7000 4450 1    60   BiDi ~ 0
22A
Text HLabel 7100 4450 1    60   BiDi ~ 0
22B
Text HLabel 7200 4450 1    60   BiDi ~ 0
22C
Text HLabel 7300 4450 1    60   BiDi ~ 0
23A
Text HLabel 7400 4450 1    60   BiDi ~ 0
23B
Text HLabel 7500 4450 1    60   BiDi ~ 0
23C
Text HLabel 7600 4450 1    60   BiDi ~ 0
24A
Text HLabel 7700 4450 1    60   BiDi ~ 0
24B
Text HLabel 7800 4450 1    60   BiDi ~ 0
24C
Text HLabel 7900 4450 1    60   BiDi ~ 0
25A
Text HLabel 8000 4450 1    60   BiDi ~ 0
25B
Text HLabel 8100 4450 1    60   BiDi ~ 0
25C
Text HLabel 8200 4450 1    60   BiDi ~ 0
26A
Text HLabel 8300 4450 1    60   BiDi ~ 0
26B
Text HLabel 8400 4450 1    60   BiDi ~ 0
26C
Text HLabel 8500 4450 1    60   BiDi ~ 0
27A
Text HLabel 8600 4450 1    60   BiDi ~ 0
27B
Text HLabel 8700 4450 1    60   BiDi ~ 0
27C
Text HLabel 8800 4450 1    60   BiDi ~ 0
28A
Text HLabel 8900 4450 1    60   BiDi ~ 0
28B
Text HLabel 9000 4450 1    60   BiDi ~ 0
28C
Text HLabel 9100 4450 1    60   BiDi ~ 0
29A
Text HLabel 9200 4450 1    60   BiDi ~ 0
29B
Text HLabel 9300 4450 1    60   BiDi ~ 0
29C
Text HLabel 9400 4450 1    60   BiDi ~ 0
30A
Text HLabel 9500 4450 1    60   BiDi ~ 0
30B
Text HLabel 9600 4450 1    60   BiDi ~ 0
30C
Text Notes 9550 3200 0    60   ~ 0
These pins implement the\nRS485 interface. To match\nthis to a microcontroller,\nlookup the Modbus protocol\nor talk to Charles
Text Label 1100 3900 1    60   ~ 0
GND1
Text Label 1700 3900 1    60   ~ 0
GND2
Text Label 2300 3900 1    60   ~ 0
GND3
Text Label 2900 3900 1    60   ~ 0
GND4
Text Label 3500 3900 1    60   ~ 0
GND5
Text Notes 750  3450 0    60   ~ 0
The supply of these rails will be done by a sub-unit in the rack. A simple board using\nlinear regulators to produce these rails with\nbasic EMI filtering is available. For more advanced power supplies, please roll your\nown (and share it!). 
Text HLabel 10200 3900 1    60   BiDi ~ 0
RS485_A
Text HLabel 10100 3900 1    60   BiDi ~ 0
RS485_B
Text HLabel 10000 3900 1    60   Output ~ 0
RS485_+5V
$Comp
L power:PWR_FLAG #FLG016
U 1 1 58996231
P 9800 4000
F 0 "#FLG016" H 9800 4095 50  0001 C CNN
F 1 "PWR_FLAG" H 9800 4180 50  0000 C CNN
F 2 "" H 9800 4000 50  0000 C CNN
F 3 "" H 9800 4000 50  0000 C CNN
	1    9800 4000
	0    -1   -1   0   
$EndComp
Connection ~ 800  4450
Connection ~ 1100 4450
Wire Wire Line
	1100 4450 1100 3900
Connection ~ 1400 4450
Wire Wire Line
	1400 4450 1400 4150
Connection ~ 1700 4450
Wire Wire Line
	1700 4450 1700 3900
Connection ~ 2000 4450
Wire Wire Line
	2000 4450 2000 4150
Connection ~ 2300 4450
Wire Wire Line
	2300 4450 2300 3900
Connection ~ 2600 4450
Wire Wire Line
	2600 4450 2600 4150
Connection ~ 2900 4450
Wire Wire Line
	2900 4450 2900 3900
Connection ~ 3200 4450
Wire Wire Line
	3200 4450 3200 4150
Connection ~ 3500 4450
Wire Wire Line
	3500 4450 3500 3900
Connection ~ 3800 4450
Wire Wire Line
	3800 4450 3800 4150
Connection ~ 4100 4450
Wire Wire Line
	4100 4450 4100 3900
Connection ~ 4400 4450
Wire Wire Line
	4400 4450 4400 4150
Connection ~ 4700 4450
Wire Wire Line
	4700 4450 4700 3900
Connection ~ 5000 4450
Wire Wire Line
	5000 4450 5000 4150
Connection ~ 5300 4450
Wire Wire Line
	5300 4450 5300 3900
Connection ~ 9800 4450
Wire Wire Line
	9800 4450 9800 4000
Wire Wire Line
	10000 3900 10000 4150
Wire Wire Line
	10100 4450 10100 3900
$Comp
L power:PWR_FLAG #FLG017
U 1 1 58996356
P 10000 4150
F 0 "#FLG017" H 10000 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 10000 4330 50  0000 C CNN
F 2 "" H 10000 4150 50  0000 C CNN
F 3 "" H 10000 4150 50  0000 C CNN
	1    10000 4150
	0    -1   -1   0   
$EndComp
Connection ~ 9800 4000
Wire Wire Line
	9800 4000 9800 3900
Wire Wire Line
	3200 4450 3300 4450
Wire Wire Line
	2900 4450 3000 4450
Wire Wire Line
	2600 4450 2700 4450
Wire Wire Line
	2300 4450 2400 4450
Wire Wire Line
	2000 4450 2100 4450
Wire Wire Line
	1700 4450 1800 4450
Wire Wire Line
	9800 4450 9900 4450
Wire Wire Line
	1400 4450 1500 4450
Wire Wire Line
	1100 4450 1200 4450
Wire Wire Line
	5300 4450 5400 4450
Wire Wire Line
	5000 4450 5100 4450
Wire Wire Line
	4700 4450 4800 4450
Wire Wire Line
	4400 4450 4500 4450
Wire Wire Line
	4100 4450 4200 4450
Wire Wire Line
	3800 4450 3900 4450
Wire Wire Line
	3500 4450 3600 4450
Wire Wire Line
	800  4450 900  4450
Wire Wire Line
	3100 4450 3200 4450
Wire Wire Line
	2800 4450 2900 4450
Wire Wire Line
	2500 4450 2600 4450
Wire Wire Line
	2200 4450 2300 4450
Wire Wire Line
	1900 4450 2000 4450
Wire Wire Line
	1600 4450 1700 4450
Wire Wire Line
	9700 4450 9800 4450
Wire Wire Line
	1300 4450 1400 4450
Wire Wire Line
	1000 4450 1100 4450
Wire Wire Line
	5200 4450 5300 4450
Wire Wire Line
	4900 4450 5000 4450
Wire Wire Line
	4600 4450 4700 4450
Wire Wire Line
	4300 4450 4400 4450
Wire Wire Line
	4000 4450 4100 4450
Wire Wire Line
	3700 4450 3800 4450
Wire Wire Line
	3400 4450 3500 4450
Wire Wire Line
	700  4450 800  4450
Text Label 2850 5700 2    60   ~ 0
GND1
Text Label 2850 5800 2    60   ~ 0
GND2
Text Label 2850 5900 2    60   ~ 0
GND3
Text Label 2850 6000 2    60   ~ 0
GND4
Text Label 2850 6100 2    60   ~ 0
GND5
Text Label 2850 6200 2    60   ~ 0
GND6
Text Label 2850 6300 2    60   ~ 0
GND7
Text Label 2850 6400 2    60   ~ 0
GND8
Text HLabel 2900 6700 2    60   Output ~ 0
GND
Wire Wire Line
	2850 6700 2900 6700
Wire Wire Line
	2850 5700 2850 6500
$Comp
L power:PWR_FLAG #FLG0102
U 1 1 5BB6035E
P 2850 6500
F 0 "#FLG0102" H 2850 6595 50  0001 C CNN
F 1 "PWR_FLAG" H 2850 6680 50  0000 C CNN
F 2 "" H 2850 6500 50  0000 C CNN
F 3 "" H 2850 6500 50  0000 C CNN
	1    2850 6500
	0    1    1    0   
$EndComp
Connection ~ 2850 6500
Wire Wire Line
	2850 6500 2850 6700
$Comp
L power:PWR_FLAG #FLG0103
U 1 1 5BB6F5D1
P 3200 4150
F 0 "#FLG0103" H 3200 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 3200 4330 50  0000 C CNN
F 2 "" H 3200 4150 50  0000 C CNN
F 3 "" H 3200 4150 50  0000 C CNN
	1    3200 4150
	0    1    1    0   
$EndComp
Connection ~ 3200 4150
Wire Wire Line
	3200 4150 3200 3900
$Comp
L power:PWR_FLAG #FLG0104
U 1 1 5BB6F5E4
P 3800 4150
F 0 "#FLG0104" H 3800 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 3800 4330 50  0000 C CNN
F 2 "" H 3800 4150 50  0000 C CNN
F 3 "" H 3800 4150 50  0000 C CNN
	1    3800 4150
	0    1    1    0   
$EndComp
Connection ~ 3800 4150
Wire Wire Line
	3800 4150 3800 3900
$Comp
L power:PWR_FLAG #FLG0105
U 1 1 5BB6F5F3
P 4400 4150
F 0 "#FLG0105" H 4400 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 4400 4330 50  0000 C CNN
F 2 "" H 4400 4150 50  0000 C CNN
F 3 "" H 4400 4150 50  0000 C CNN
	1    4400 4150
	0    1    1    0   
$EndComp
Connection ~ 4400 4150
Wire Wire Line
	4400 4150 4400 3900
$Comp
L power:PWR_FLAG #FLG0106
U 1 1 5BB6F615
P 5000 4150
F 0 "#FLG0106" H 5000 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 5000 4330 50  0000 C CNN
F 2 "" H 5000 4150 50  0000 C CNN
F 3 "" H 5000 4150 50  0000 C CNN
	1    5000 4150
	0    1    1    0   
$EndComp
Connection ~ 5000 4150
Wire Wire Line
	5000 4150 5000 3900
$Comp
L power:PWR_FLAG #FLG0107
U 1 1 5BB6F624
P 2600 4150
F 0 "#FLG0107" H 2600 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 2600 4330 50  0000 C CNN
F 2 "" H 2600 4150 50  0000 C CNN
F 3 "" H 2600 4150 50  0000 C CNN
	1    2600 4150
	0    1    1    0   
$EndComp
Connection ~ 2600 4150
Wire Wire Line
	2600 4150 2600 3900
$Comp
L power:PWR_FLAG #FLG0108
U 1 1 5BB6F63F
P 2000 4150
F 0 "#FLG0108" H 2000 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 2000 4330 50  0000 C CNN
F 2 "" H 2000 4150 50  0000 C CNN
F 3 "" H 2000 4150 50  0000 C CNN
	1    2000 4150
	0    1    1    0   
$EndComp
Connection ~ 2000 4150
Wire Wire Line
	2000 4150 2000 3900
$Comp
L power:PWR_FLAG #FLG0109
U 1 1 5BB6F64E
P 1400 4150
F 0 "#FLG0109" H 1400 4245 50  0001 C CNN
F 1 "PWR_FLAG" H 1400 4330 50  0000 C CNN
F 2 "" H 1400 4150 50  0000 C CNN
F 3 "" H 1400 4150 50  0000 C CNN
	1    1400 4150
	0    1    1    0   
$EndComp
Connection ~ 1400 4150
Wire Wire Line
	1400 4150 1400 3900
Connection ~ 10000 4150
Wire Wire Line
	10000 4150 10000 4450
Wire Wire Line
	10200 3900 10200 4450
Text HLabel 4400 3900 1    60   Output ~ 0
+5V
Text HLabel 3800 3900 1    60   Output ~ 0
USER2
Text Notes 700  4400 0    20   ~ 0
Reserved for\nfuture use
$EndSCHEMATC
