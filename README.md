wiring for soil sensor:  
Red - 3.3V.  
White - A4.  
Green - A5.  
Black - GND.  

Must include adafruit seesaw libray and change the .txt file to include these lines:
<img width="1437" height="746" alt="image" src="https://github.com/user-attachments/assets/68d61b51-5d6d-4a43-96f4-73755ca66d37" />
Copy and paste the following lines in the .txt file as shown:  
#undef pinMode  
#undef digitalWrite  
#undef digitalRead  
#undef analogRead  
#undef analogWrite  
#undef touchRead  


Follow this Wiki on setting up the pH sensor:  
https://wiki.dfrobot.com/PH_meter_SKU__SEN0161_  

