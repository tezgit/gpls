<body bgcolor="#000">

<img src="img/gpls-logo.png">

[CALCULATIONS OF BATTERY CONSUMPTION WITH LED ANIMATIONS (TeZ/ESP32 system)](https://chat.deepseek.com/share/gyjm5m4ut8u62b4zqi)


I want to calculate the realistic duration of a 2000maH LiPo battery for this system with a RGBW strip of 20 neopixels, driven by ESP32-C6 Super Mini board, running an animation sequence with RGBW color and at a brightness of 127 (50% of maximum level). The animation comprises :
anim_1  (8 seconds) :  2 sec full red,  2 sec full green,  2 sec full blue,  2 sec full white
1 second black
anim_2 (4 seconds) :  quick chase of r-g-b-w colors
1 second black
anim_3  (4 seconds): strobe at 15Hz changing colors r-g-b-w
1 scond black
anim_4 (1 second): 1 second flash with all colors on at the same time.

After this 4 animations the ESP32 board goes in deep sleep mode and pauses for 30 seconds. 
How long will realistically and conservatively the battery (originally fully charged) last?

Conservative Realistic Estimate: 
In the real world, factors like battery aging, voltage regulator inefficiency (if used), and voltage drop under load mean you won't get 100% of the theoretical capacity. 

A good rule of thumb is to expect 80-85% of the calculated value.


Final Conservative Runtime Estimate: 13.75 hours * 0.80 ≈ 11 hours 


<img src="img/gpls-circuit-v1.jpg">
<img src="img/gpls-parts.jpg">

<video controls width="100%">
    <source src="video/animation-test-01.mp4" type="video/mp4">
    Your browser does not support the video tag.
</video>

<img src="img/code-parameters.jpg">
<img src="img/esp32-c6-board.jpg">
<img src="img/esp32-c6-pinout.jpg">
<img src="img/wemos-shield.jpg">



