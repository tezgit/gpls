<body bgcolor="#000">

<img src="img/gpls-logo.png">

[CALCULATIONS OF BATTERY CONSUMPTION WITH LED ANIMATIONS (TeZ/ESP32-C6 system)](https://chat.deepseek.com/share/gyjm5m4ut8u62b4zqi)


Calculating the realistic duration of a 2000maH LiPo battery for this system with a RGBW strip of 20 neopixels, driven by ESP32-C6 Super Mini board, running an animation sequence with RGBW color and at a brightness of 127 (50% of maximum level). The animation comprises :
anim_1  (8 seconds) :  2 sec full red,  2 sec full green,  2 sec full blue,  2 sec full white
1 second black
anim_2 (4 seconds) :  quick chase of r-g-b-w colors
1 second black
anim_3  (4 seconds): strobe at 15Hz changing colors r-g-b-w
1 scond black
anim_4 (1 second): 1 second flash with all colors on at the same time.

After this 4 animations the ESP32 board goes in deep sleep mode and pauses for 30 seconds. 

Conservative Realistic Estimate: 
In the real world, factors like battery aging, voltage regulator inefficiency (if used), and voltage drop under load mean you won't get 100% of the theoretical capacity. 

A good rule of thumb is to expect 80-85% of the calculated value.

Final Conservative Runtime Estimate: 13.75 hours * 0.80 ≈ 11 hours 

<img src="img/gpls-breadboard.jpg">
Setting the ESP32-C6 to Deep Sleep mode via its internal RTC is a perfect solution for this application. <br>
TeZ's tests with his circuit and a 1100maH battery confirmed a steady 7 hours at pretty much full brightness and 2 more hours at a slightly reduced brightness (maybe 75%) still allowing a WiFi hotspost to be activated (not ttrivial because it requires significant additional current, especially the moment it has to start or connect to a network). It would possibly run for another 1 or two hours.
Doubling the battery capacity to 2000 maH a likely 15+ hours is expected, running the cycle described above.
<hr>
<img src="video/anim-test-01.gif">   
<hr>
<img src="img/gpls-circuit-v1.jpg">
<hr>

A set of parameters / variables can be configured to be changed via browser-based GUI when the AP (access Point) is activate by the system.

<img src="img/code-parameters.jpg">

<img src="img/gpls-webgui.jpg">
In order to activate the AP, the push button can be pressed while the animations are running. A single blue led will be on to indicate that the AP WiFi hotspot (GPLS1 or GPLS2) is available.

<img src="img/AP-hotspot.jpg">

<img src="img/AP-credentials.jpg">

Once connected to the AP (GPLS1 or GPLS2) type **http://gpls.local**  or  **http://192.168.4.1** in the address bar of your browser.
<hr>

<img src="img/gpls-ports.jpg">

## PUSH BUTTON FUNCTIONS

1 - one push while animations are running: activates WiFi hotspot (GPLS1 for unit 1 / GPLS2 for unit 2).
The  onboard led of the ESP32 and the 1st neopixel will turn full blue to indicate that the Access Point has been created.

2 - one push while in Sleep Mode:  reboots the board and restarts the animations.

3 - keep pushed for 5 seconds (while animations are running): goes in Deep Sleep Mode, ultra-minimal consumption of energy, like it's switched off but can still be rebooted with another push.
The onboard led and all the neopixels of the 2 strips will first flash yellow and then turn blue and slowly fade out to black.


## FIRMWARE UPDATE VIA ARDUINO

The Arduino IDE must be installed and configured so that it can work with ESPRESSIF ESP32 -based chips and dev boards.
Follow the simple guide from Adafruit and then select 
**ESP32C6 Dev Module** (instead of the Adafruit Feather board).

[https://learn.adafruit.com/adafruit-esp32-c6-feather/arduino-ide-setup-2](https://learn.adafruit.com/adafruit-esp32-c6-feather/arduino-ide-setup-2)

Then check the [code/arduino](code/arduino) section of this github repository and load the firmware version you wish to edit in the Arduino IDE. When done with edits just click upload (it will recompile the code and upload it to the board).

<hr>


[<img src="img/esp32-c6-board.jpg"> ESP32-C6 Super Mini](https://www.espboards.dev/esp32/esp32-c6-super-mini/)

[<img src="img/esp32-c6-pinout.jpg">](https://www.espboards.dev/esp32/esp32-c6-super-mini/)


[<img src="img/wemos-shield.jpg">](https://docs.wemos.cc/en/latest/d1_mini_shield/battery.html)

<hr>

<img src="img/gpls-parts.jpg">
<img src="img/boards-01.jpg">
<img src="img/boards-02.jpg">
<img src="img/gpls-boxed.jpg">
<img src="img/gpls-3d-01.jpg">

Model files for the 3D printed case are in [STL folder](STL/).

<img src="img/gpls-box.jpg">

