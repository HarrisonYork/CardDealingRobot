#include <Servo.h>
#include <IRremote.hpp>

const int IR_RECEIVE = 2;

// servo pins
Servo s1; // 10

int numPlayers = 0;
int roundState = 0;
int tableAngleStart = 30;

const int DC_A = 7;
const int DC_B = 8;
const int enable = 6;

void setup() {
  Serial.begin(9600);
  IrReceiver.begin(IR_RECEIVE, ENABLE_LED_FEEDBACK);

  s1.attach(10);
  pinMode(DC_A, OUTPUT);
  pinMode(DC_B, OUTPUT);
  pinMode(enable, OUTPUT);

  Serial.println("Setup complete. Waiting for number input.");
}

void loop() {
  // check for input from remote controller
  uint16_t rc_input = getRemoteInput();

  Serial.println(rc_input);

  int rc_code = convertInput(rc_input);

  // no code or button is unmapped
  if (rc_code == -1) {
    return;
  }

  Serial.println("Input received: " + rc_code);

  if (roundState == 0 && rc_code > 0 && rc_code < 10) {
    numPlayers = rc_code;
    
    Serial.print("Received player count. Dealing for ");
    Serial.print(numPlayers);
    Serial.println(" players.");

    dealPlayers();
    
    roundState = 1;
  } 
  else if (roundState == 0 && rc_code == 10 && numPlayers > 0) {
    Serial.print("Dealing for ");
    Serial.print(numPlayers);
    Serial.println(" players.");
    dealPlayers();
    
    roundState = 1;
  }
  else if (roundState == 1) {
    if (rc_code == 10) {
      Serial.println("Dealing flop.");
      dealFlop();
      roundState = 2;
    }

  }
  else if (roundState == 2) {
    if (rc_code == 10) {
      Serial.println("Dealing turn.");
      dealOne(120);
      roundState = 3;
    }
    
  }
  else if (roundState == 3) {
    if (rc_code == 10) {
      Serial.println("Dealing river.");
      dealOne(150);
      roundState = 0;
    }

  }
}

int convertInput(uint16_t commandCode) {
  switch (commandCode) {
    case (0x16):
      return 0;
    case (0xC):
      return 1;
    case (0x18):
      return 2;
    case (0x5E):
      return 3;
    case (0x8):
      return 4;
    case (0x1C):
      return 5;
    case (0x5A):
      return 6;
    case (0x42):
      return 7;
    case (0x52):
      return 8;
    case (0x4A):
      return 9;
    
    case (0x40): // play
      return 10;
    case (0x45): // power
      return 11;

    default: // unmapped button
      return -1;
  }
}

uint16_t getRemoteInput() {
  uint16_t rc_input = -1;

  if (IrReceiver.decode()) {   
    rc_input = IrReceiver.decodedIRData.command;
    // print IR code to Serial Monitor
    IrReceiver.printIRResultShort(&Serial);
    // delay to avoid counting single press as multiple
    delay(200);
    IrReceiver.resume();
  }

  return rc_input;
}

void dealPlayers() {
  // must deal to 1-9 players (1 is a demo)
  if (numPlayers <= 0 || numPlayers > 9) {
    return;
  }

  int angle = 0;
  int angleDiff = 160 / numPlayers;

  for (int r = 0; r < 2; r++) {
    for (int i = 0; i < numPlayers; i++) {
        rotateBase(angle);

        Serial.print("Dealing player number ");
        Serial.println((i+1));

        dealPlayerCard();

        angle += angleDiff;
    }
    if (r == 0) Serial.println("Dealing second cards.");
    angle = 0;
  }
  
}

void rotateBase(int angle) {
  // rotate the base servo
  Serial.print("Moving to ");
  Serial.println(angle);
  s1.write(angle);
  delay(500);
}

void dealPlayerCard() {
  // deal a single card
  forward(255);
  delay(130);
  backward(255);
  delay(500);
  disable();
  delay(200);
}

void dealFlop() {
  // must deal to 1-9 players (1 is a demo)
  if (numPlayers <= 0 || numPlayers > 9) {
    return;
  }

  int angle = tableAngleStart;
  int angleDiff = tableAngleStart;

  for (int i = 0; i < 3; i++) {
    rotateBase(angle);
    Serial.print(angle);
    Serial.println("Dealing a flop card.");

    dealTableCard();

    angle += angleDiff;
  }
}

void dealTableCard() {
  dealPlayerCard();
  // forward(200);
  // delay(350);
  // backward(255);
  // delay(300);
  // disable();
}

void dealOne(int angleStart) {
  rotateBase(angleStart);
  Serial.println("Dealing a card.");
  dealTableCard();
  delay(500);
}

void forward(int speed) {
  if (speed < 0 || speed > 255) {
    return;
  }
  analogWrite(enable, speed);
  digitalWrite(DC_A, HIGH);
  digitalWrite(DC_B, LOW);

}

void backward(int speed) {
  if (speed < 0 || speed > 255) {
    return;
  }
  analogWrite(enable, speed);
  digitalWrite(DC_A, LOW);
  digitalWrite(DC_B, HIGH);
}

void disable() {
  analogWrite(enable, 0);
}



