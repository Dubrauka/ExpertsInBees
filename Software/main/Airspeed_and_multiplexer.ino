#include "DFRobot_PAV3000.h"
#include <DFRobot_LIS2DH12.h>
#include "DFRobot_I2C_Multiplexer.h"



/*Create an I2C Multiplexer object, the address of I2C Multiplexer is 0X70*/
DFRobot_I2C_Multiplexer I2CMulti(&Wire, 0x70);
DFRobot_PAV3000 AirSpeed;
DFRobot_LIS2DH12 acce(&Wire,0x18);
void setup(void){
  Serial.begin(115200);
  Wire.setPins(21,22);
  I2CMulti.begin();


  for(uint8_t i=0;i<3;i++){
   I2CMulti.selectPort(i);
  
   Serial.println(i);
   while(!AirSpeed.setRange(AIRFLOW_RANGE_15_MPS)){
        Serial.println("Device init error");
        delay(100);
   }
  }

  for(uint8_t i=4;i<6;i++){
    I2CMulti.selectPort(i);
    while(!acce.begin()){
    Serial.println("Initialization failed, please check the connection and I2C address settings");
    delay(1000);
    }
    //Get chip id
   Serial.print("chip id : ");
   Serial.println(acce.getID(),HEX);
   acce.setRange(/*Range = */DFRobot_LIS2DH12::eLIS2DH12_4g);
   acce.setAcquireRate(/*Rate = */DFRobot_LIS2DH12::eLowPower_400Hz);
   Serial.print("Acceleration:\n");
   delay(250);
  }
  
}

void loop(void){
  
  for(uint8_t i=0;i<3;i++){
  I2CMulti.selectPort(i);
  Serial.printf("air speed %d: %f m/s \n",i+1,AirSpeed.readMeterPerSec());
  }
  for(uint8_t i=4;i<6;i++){
  I2CMulti.selectPort(i);
  long ax,ay,az;
  //The measurement range can be ±100g or ±200g set by the setRange() function
  ax = acce.readAccX();//Get the acceleration in the x direction
  ay = acce.readAccY();//Get the acceleration in the y direction
  az = acce.readAccZ();//Get the acceleration in the z direction
  //Print acceleration
  Serial.printf("x %d: ",i);
  Serial.print(ax);
  Serial.printf(" mg\t  y %d: ",i);
  Serial.print(ay);
  Serial.printf(" mg\t  z %d: ",i);
  Serial.print(az);
  Serial.println(" mg");
  }
  delay(300);
}

