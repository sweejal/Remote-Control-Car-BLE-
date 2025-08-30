const int EN = 9;
const int EN2 = 10;
const int MC1 = 3;
const int MC2 = 2;
const int MC3 = 4;
const int MC4 = 5;
const int LW = 12;
const int RW = 8;
const int LS = A4;
const int MS = A3;
const int RS = A2;
const int P1 = 6;   //forward
const int P2 = 7;   //reverse
const int P3 = 11;  //stop
const int P4 = 19;  //turnleft
const int P5 = 13;  //turnright
const int P6 = 18;  //toggle

int rate = 200;
int shade = 700;


void setup() {
  // put your setup code here, to run once:
  pinMode(EN, OUTPUT);
  pinMode(MC1, OUTPUT);
  pinMode(MC2, OUTPUT);
  pinMode(EN2, OUTPUT);
  pinMode(MC3, OUTPUT);
  pinMode(MC4, OUTPUT);
  pinMode(LW, INPUT);
  pinMode(RW, INPUT);
  pinMode(LS, INPUT);
  pinMode(MS, INPUT);
  pinMode(RS, INPUT);
  Serial.begin(9600);
}

void loop() {


  int f = digitalRead(P1);
  int b = digitalRead(P2);
  int s = digitalRead(P3);
  int l = digitalRead(P4);
  int r = digitalRead(P5);
  int t = digitalRead(P6);
  int SL = analogRead(LS);
  int SM = analogRead(MS);
  int SR = analogRead(RS);
  int WL = digitalRead(LW);
  int WR = digitalRead(RW);

  /*
Serial.print(SL);
Serial.print(" ");
Serial.print(SM);
Serial.print(" ");
Serial.println(SR);
*/
  if (f == HIGH) {
    forward(rate);
    forward2(rate);
  }

  else if (b == HIGH) {
    reverse(rate);
    reverse2(rate);
  }

  else if (s == HIGH) {
    brake();
    brake2();
  }

  else if (l == HIGH) {
    forward2(rate);
    reverse(rate);
  }

  else if (r == HIGH) {
    forward(rate);
    reverse2(rate);
  }

  else if (t == HIGH) {
    if (SL < shade) {
      if (SM >= shade) {
        if (SR >= shade) {
          brake2();
          forward(rate);
        } else if (SR < shade) {
          forward(rate);
          forward2(rate);
          delay(100);
          brake();
          brake2();
          delay(100);
        }
      } else if (SM < shade) {
        if (SR >= shade) {
          brake2();
          forward(rate);
        } else if (SR < shade) {
          reverse(rate);
          reverse2(rate);
          delay(100);
          brake();
          brake2();
          delay(100);
        }
      }
    } else if (SL >= shade) {
      if (SM >= shade) {
        if (SR >= shade) {
          forward2(rate);
          forward(rate);
          delay(100);
          brake();
          brake2();
          delay(100);
        } else if (SR < shade) {
          brake();
          forward2(rate);
        }
      } else if (SM < shade) {
        if (SR >= shade) {
          forward2(rate);
          forward(rate);
        } else if (SR < shade) {
          brake();
          forward2(rate);
        }
      }
    }
  }

  if (WL == 0) {
    brake();
    brake2();
    delay(2000);
    reverse(rate);
    reverse2(rate);
    delay(1000);
    forward(rate);
    reverse2(rate);
    delay(500);
  } 
  else if (WR == 0) {
    brake();
    brake2();
    delay(2000);
    reverse(rate);
    reverse2(rate);
    delay(1000);
    forward2(rate);
    reverse(rate);
    delay(500);

  } else {
    forward(rate);
    forward2(rate);
  }
}

void forward(int rate) {
  digitalWrite(EN, LOW);
  digitalWrite(MC1, HIGH);
  digitalWrite(MC2, LOW);
  analogWrite(EN, rate);
}

void forward2(int rate) {
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, HIGH);
  digitalWrite(MC4, LOW);
  analogWrite(EN2, rate);
}

void reverse(int rate) {
  digitalWrite(EN, LOW);
  digitalWrite(MC1, LOW);
  digitalWrite(MC2, HIGH);
  analogWrite(EN, rate);
}

void reverse2(int rate) {
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, LOW);
  digitalWrite(MC4, HIGH);
  analogWrite(EN2, rate);
}

void brake() {
  digitalWrite(EN, LOW);
  digitalWrite(MC1, LOW);
  digitalWrite(MC2, LOW);
  digitalWrite(EN, HIGH);
}

void brake2() {
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, LOW);
  digitalWrite(MC4, LOW);
  digitalWrite(EN2, HIGH);
}
