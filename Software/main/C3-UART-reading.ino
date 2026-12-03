#define RXD2 20
#define TXD2 21
String readLineWithTimeout(HardwareSerial &serialPort, unsigned long timeoutMs = 300) //plug in what Serial Port you want to read from and what is the timeout  
{
  unsigned long startTimeMs = millis(); //read at what moment you start the reading
  String lineBuffer = "";// create a string that is going to store the readings as a string

  while (millis() - startTimeMs < timeoutMs) {  //read while the reading time is shorter than the time out

    while (serialPort.available() > 0) {  //check if Serial port is available
      char incomingChar = serialPort.read(); //read the incoming character and store it

      if (incomingChar == '\n') { //if the incoming char is a new line
        lineBuffer.trim();   //trim the new line and new position charcters from our reading
        return lineBuffer;  //when we read a new line it means we are done with our reading so we return what we have read as a string
      }
      else if (incomingChar != '\r') {  //if we are not set back to the begining of a line
        lineBuffer += incomingChar; // we add the read charchter to the line buffer
      }
    }

    delay(1); // yield to FreeRTOS / feed watchdog
  }

  lineBuffer.trim();
  return lineBuffer; // empty if timeout
}
void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  Serial1.begin(115200, SERIAL_8N1,RXD2, TXD2);


}

void loop() {
  //Serial.println("I just came to say hello!");
  String yolo=readLineWithTimeout(Serial1,100);
  Serial.println(yolo);
}
