#include <Servo.h>
#include <MFRC522.h>
#include <SPI.h>
  
#define SS_PIN1  8  // ESP32 pin GPIO32
#define SS_PIN2  10  // ESP32 pin GPIO33
#define RST_PIN 9   // ESP32 pin GPIO4

Servo servo_1;  // create servo object to control a servo
Servo servo_2;
MFRC522 rfid1(SS_PIN1, RST_PIN);  // Khởi tạo module 1
MFRC522 rfid2(SS_PIN2, RST_PIN);  // Khởi tạo module 2

MFRC522::PICC_Type piccType1, piccType2;
int mode = 0; // 0: Tự động, 1: Thủ công
int servoPin_1 = A0;
int servoPin_2 = A1;   
int pir_1 = 2;                // Chân cho cảm biến PIR1
int pir_2 = 3;                // Chân cho cảm biến PIR2
int angle_1 = 0; 
int angle_2 = 0;   
int current_angle_1 =0;   
int current_angle_2 =0;  
int pirState_1;
int pirState_2;
String data_read = "";
void setup() {
  Serial.begin(9600);
  servo_1.attach(servoPin_1);  // attaches the servo on pin 9 to the servo object
  servo_2.attach(servoPin_2);    // Gắn servo vào chân
  servo_1.write(angle_1);         // Đặt góc ban đầu cho servo
  servo_2.write(angle_2);         // Đặt góc ban đầu cho servo
  pinMode(pir_1, INPUT);       // Chân cảm biến PIR1
  pinMode(pir_2, INPUT);       // Chân cảm biến PIR2
  pinMode(SS_PIN1, OUTPUT);  // Thiết lập chân SS cho module 1
  pinMode(SS_PIN2, OUTPUT);  // Thiết lập chân SS cho module 2

  digitalWrite(SS_PIN1, HIGH);  // Vô hiệu hóa module 1 ban đầu
  digitalWrite(SS_PIN2, HIGH);  // Vô hiệu hóa module 2 ban đầu

  SPI.begin(); // Khởi tạo SPI bus
  rfid1.PCD_Init(); // Init MFRC522 module 1
  rfid2.PCD_Init(); // Init MFRC522 module 2
}

void openservo1(){
      for (angle_1 = 0; angle_1 < 90; angle_1 += 1) { // Mở servo dần từ 0 đến 90 độ
        servo_1.write(angle_1);
        delay(10); // Delay nhỏ để servo di chuyển mượt mà
      }
}
//servo1
void closeservo1(){
      for (angle_1 = 90; angle_1 > 0; angle_1 -= 1) { // Đóng servo dần từ 90 đến 0 độ
        servo_1.write(angle_1);
        delay(10); // Delay nhỏ để servo di chuyển mượt mà
      }
}
//servo2
void openservo2(){
      for (angle_2 = 0; angle_2 < 90; angle_2 += 1) { // Mở servo dần từ 0 đến 90 độ
        servo_2.write(angle_2);
        delay(10); // Delay nhỏ để servo di chuyển mượt mà
      }
}

void closeservo2(){
      for (angle_2 = 90; angle_2 > 0; angle_2 -= 1) { // Đóng servo dần từ 90 đến 0 độ
        servo_2.write(angle_2);
        delay(10); // Delay nhỏ để servo di chuyển mượt mà
      }
}
void handleCommand(String command) {
  if (command == "Open_in") {  // Lệnh mở servo đến 90 độ
    openservo1();
    while (digitalRead(pir_1) == LOW) {
      delay(100);
    }
    delay(2000);
    closeservo1();
  }
  else if (command == "Open_out") {  // Lệnh đóng servo về 0 độ
    openservo2();
    while (digitalRead(pir_2) == LOW) {
      delay(100);
    }
    delay(2000);
    closeservo2();
  }

}
void setMode(String command) {
  if (command ==  "mode_0" ) {
    mode = 0; // Chuyển sang chế độ thủ công
  } else if (command ==  "mode_1" ) {
    mode = 1; // Chuyển sang chế độ tự động
  }
}
void serialEvent() {
  while (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    if (command == "mode_0" || command == "mode_1") {
      setMode(command);
    }else if (command == "ID_in" || command == "ID_out"){
      data_read = command;    
    }else if (command == "Open_out" || command == "Open_in") {
      handleCommand(command);
    }
  }
}
void scanRFID(MFRC522 &rfid, int ssPin, char prefix) {
    digitalWrite(ssPin, LOW); // Kích hoạt module
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      // Chuyển UID thành chuỗi
      String uidString = "";
      for (int i = 0; i < rfid.uid.size; i++) {
        if (rfid.uid.uidByte[i] < 0x10) {
          uidString += "0"; // Thêm '0' nếu byte nhỏ hơn 16
        }
        uidString += String(rfid.uid.uidByte[i], DEC); // Chuyển thành chuỗi HEX
      }
    // if (rfid.PICC_IsNewCardPresent()) {
    //   if (rfid.PICC_ReadCardSerial()) {
    //     String uidString = String(rfid.uid.uidByte[0]) + String(rfid.uid.uidByte[1]) + String(rfid.uid.uidByte[2]) + String(rfid.uid.uidByte[3]);
        // for (int i = 0; i < rfid.uid.size; i++) {
        //   Serial.print(rfid.uid.uidByte[i] < 0x10 ? "0" : "");
        //   Serial.print(rfid.uid.uidByte[i], HEX);
        // }
       Serial.print(prefix+uidString);
    }
   
    
    rfid.PICC_HaltA();       // Dừng giao tiếp với thẻ
    rfid.PCD_StopCrypto1();  // Kết thúc mã hóa
    SPI.endTransaction();    // Kết thúc giao dịch SPI
    digitalWrite(ssPin, HIGH); // Vô hiệu hóa module
}
void loop() {
  // Kiểm tra dữ liệu từ Serial
   static unsigned long lastScanTime = 0;  // Thời gian quét lần trước
   const unsigned long scanInterval = 200; // Khoảng thời gian giữa các lần quét (ms) 
   if (mode == 0) {
    if (millis() - lastScanTime >= scanInterval) {
      lastScanTime = millis();  // Cập nhật thời gian quét
      scanRFID(rfid1, SS_PIN1, '@');  // Quét module 1
      delay(50);  // Nghỉ nhỏ để tránh xung đột
      scanRFID(rfid2, SS_PIN2, '&');  // Quét module 2
    }
  } 

  // Chế độ thủ công
  else if (mode == 1) {
    if (data_read == "ID_in") {
      scanRFID(rfid1, SS_PIN1, '@');  // Quét module 1
      data_read = "";  // Xóa lệnh sau khi xử lý
    } else if (data_read == "ID_out") {
      scanRFID(rfid2, SS_PIN2, '&');  // Quét module 2
      data_read = "";  // Xóa lệnh sau khi xử lý
    }
  }
}


